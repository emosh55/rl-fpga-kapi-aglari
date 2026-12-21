"""Genel 8 bit MLP icin ELLE YAZILMIS Verilog cekirdegi (gen/gen_mlp_v.py'nin istedigi kadar katmanli hali): carpmalar
DSP48'de, zaman paylasimli, agirliklar sabit ROM (LUT). Portlar hls4ml cekirdegiyle ayni (hk_<etiket>, ap_ctrl_hs +
ap_vld; girisler input_1, cikislar layer<2L>_out_<o>), yani gen/gen_pbk.py kabugu degismeden kullanilabilir.
Hesap gen_klasik_c.forward_int ile birebir (tamsayi): her katmanda acc = (sum W h) << sh_acc + B << sh_b;
gizli katmanda h' = min(amax, (max(acc, 0) + yarim) >> (F - Fo)); son katmanda cikis ap_fixed<32,16> ham = acc << (16 - F).

Katmanlar SIRAYLA hesaplanir (k. katman k-1. bitince baslar). Her katman icin (g, p):
  noronlar g'li gruplara, her noronun girisleri p parcaya bolunur; serit sayisi (n_out / g) * p, serit basina 1 DSP;
  serit, grubundaki g noronun kendi parcasini sirayla toplar: g * ceil(n_in / p) cevrim.
  Boru hatti: 1 giris secimi + ROM (A/B), 2 carpim (M), 3 birikec (P), 4 kismi toplam kaydi, 5 parca toplami + sapma +
  ReLU/yuvarlama/doyma -> katman cikis kaydi. Katman bitis darbesi 6. asamada.
Kullanim:
  python gen/gen_mlp_v2.py --net pendubot_t6_K-64_b8_m_s0 --tag pb_64_v2 --kat 2,1 1,4 --dogrula 2000
  python gen/gen_mlp_v2.py --net pendubot_t6r_K-64x32_b8_m_s0 --tag pb_6432_v --kat 4,1 1,1 1,2 --dogrula 2000
  -> hw/ip/pbv/hk_<etiket>.v ; --dogrula N: iverilog ile N giris (uc degerler dahil) forward_int'e karsi."""
import argparse, json, math, os, subprocess, sys, tempfile
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_klasik_c as gk


def sv(v, w):
    """isaretli sabit, Verilog: -5 -> -8'sd5"""
    return f"-{w}'sd{-int(v)}" if v < 0 else f"{w}'sd{int(v)}"


def bl(m):
    """|deger| <= m olan isaretli sayilar icin bit genisligi"""
    return int(m).bit_length() + 1


def plan(net):
    d = json.load(open(f"data/klasik/{net}.json"))
    P = gk.plan(d)
    assert all(p["relu"] for p in P[:-1]) and not P[-1]["relu"]
    assert P[-1]["F"] <= 16
    for p in P[:-1]:
        assert p["F"] - p["Fo"] >= 1 and p["amax"] == 255
    return d, P


def core(P, kat, mod):
    L = len(P)
    D = P[0]["W"].shape[1]
    A = P[-1]["W"].shape[0]
    out = f"layer{2 * L}_out"
    assert len(kat) == L
    info = []
    inmax = 128
    for k, (p, (g, pp)) in enumerate(zip(P, kat)):
        W = p["W"]
        M, N = W.shape
        assert M % g == 0, f"katman {k + 1}: {M} noron {g}'e bolunmuyor"
        Cp = -(-N // pp)
        S, C = (M // g) * pp, g * Cp
        Wp = np.zeros((M, pp * Cp), np.int64)
        Wp[:, :N] = W
        assert np.abs(W).max() <= 128
        part = max(int(np.abs(Wp[o, q * Cp:(q + 1) * Cp]).sum()) * inmax for o in range(M) for q in range(pp))
        tot = max(int(np.abs(W[o]).sum()) * inmax for o in range(M))
        acc = max((int(np.abs(W[o]).sum()) * inmax << p["sh_acc"]) + (abs(int(p["B"][o])) << p["sh_b"]) for o in range(M))
        if not p["relu"]:
            assert acc << (16 - p["F"]) < 2 ** 31
        info.append(dict(M=M, N=N, g=g, pp=pp, Cp=Cp, S=S, C=C, Wp=Wp, wP=bl(part), wT=bl(tot), wA=bl(acc) + 1,
                         relu=p["relu"], p=p))
        inmax = 255
    dsp = sum(i["S"] for i in info)
    Lv = [f"""// Otomatik uretildi: gen/gen_mlp_v2.py. Elle degistirmeyin.
// {mod}: {" -> ".join([str(D)] + [str(i["M"]) for i in info])}, 8 bit, elle yazilmis cekirdek, hls4ml ile ayni portlar.
// Katmanlar: {"; ".join(f"{k + 1}: {i['S']} serit x {i['C']} cevrim (g {i['g']}, p {i['pp']})" for k, i in enumerate(info))}.
// DSP {dsp}.
module {mod} (
  input wire ap_clk, input wire ap_rst, input wire ap_start,
  output wire ap_done, output wire ap_idle, output wire ap_ready,
  input wire [{8 * D - 1}:0] input_1, input wire input_1_ap_vld"""]
    Lv[-1] += "".join(f",\n  output reg [31:0] {out}_{o} = 32'd0, output wire {out}_{o}_ap_vld" for o in range(A))
    Lv.append(");")
    # ROM'lar
    for k, i in enumerate(info):
        n, S, C, Cp, g, pp, Wp = k + 1, i["S"], i["C"], i["Cp"], i["g"], i["pp"], i["Wp"]
        Lv.append(f"""
  function signed [7:0] w{n}rom(input integer s, input integer c);   // serit s: grup s/{pp}, parca s%{pp}; cevrim c: noron c/{Cp}
    begin
      case (s * {C} + c)""")
        for s in range(S):
            ng, q = s // pp, s % pp
            for c in range(C):
                v = int(Wp[ng * g + c // Cp, q * Cp + c % Cp])
                if v:
                    Lv.append(f"        {s * C + c}: w{n}rom = {sv(v, 8)};")
        Lv.append(f"""        default: w{n}rom = 8'sd0;
      endcase
    end
  endfunction
  function signed [{i['wA'] - 1}:0] b{n}rom(input integer o);
    begin
      case (o)""")
        for o in range(i["M"]):
            v = int(i["p"]["B"][o]) << i["p"]["sh_b"]
            if v:
                Lv.append(f"        {o}: b{n}rom = {sv(v, i['wA'])};")
        Lv.append(f"""        default: b{n}rom = {i['wA']}'sd0;
      endcase
    end
  endfunction""")
    # kontrol
    Lv.append(f"""
  reg busy = 1'b0;
  assign ap_idle = ~busy;
  assign ap_ready = ap_start & input_1_ap_vld & ~busy;
  wire basla = ap_start & input_1_ap_vld & ~busy;
  reg signed [7:0] x [0:{D - 1}];
  integer ii;
  always @(posedge ap_clk) if (basla) for (ii = 0; ii < {D}; ii = ii + 1) x[ii] <= input_1[8*ii +: 8];
  genvar s, q, r;""")
    for k, i in enumerate(info):
        n, S, C, Cp, g, pp = k + 1, i["S"], i["C"], i["Cp"], i["g"], i["pp"]
        cb, nb, ib = max(1, (C - 1).bit_length()), max(1, (g - 1).bit_length()), max(1, (Cp - 1).bit_length())
        bas = "basla" if k == 0 else f"dn{k}"
        if k == 0:
            src = f"wire signed [8:0] in{n} [0:{pp * Cp - 1}];\n" + "\n".join(
                f"  assign in{n}[{j}] = {('{x[%d][7], x[%d]}' % (j, j)) if j < i['N'] else "9'sd0"};" for j in range(pp * Cp))
        else:
            src = f"wire signed [8:0] in{n} [0:{pp * Cp - 1}];\n" + "\n".join(
                f"  assign in{n}[{j}] = {('{1%sb0, h%d[%d]}' % (chr(39), k, j)) if j < i['N'] else "9'sd0"};" for j in range(pp * Cp))
        hdek = f"\n  wire [7:0] h{n} [0:{i['M'] - 1}];   // katman cikisi ap_ufixed<8,4> (0..255)" if i["relu"] else ""
        Lv.append(f"""
  // ================= katman {n}: {i['N']} -> {i['M']}{' ReLU' if i['relu'] else ' (cikis)'}, {S} serit x {C} cevrim ================={hdek}
  {src}
  reg i{n} = 1'b0;
  reg [{cb - 1}:0] c{n} = 0;          // katman cevrimi 0..{C - 1}
  reg [{ib - 1}:0] ci{n} = 0;         // parca icindeki giris 0..{Cp - 1}
  reg [{nb - 1}:0] cn{n} = 0;         // grup icindeki noron 0..{g - 1}
  always @(posedge ap_clk) begin
    if (ap_rst) i{n} <= 1'b0;
    else if ({bas}) begin i{n} <= 1'b1; c{n} <= 0; ci{n} <= 0; cn{n} <= 0; end
    else if (i{n}) begin
      if (c{n} == {C - 1}) i{n} <= 1'b0;
      c{n} <= c{n} + 1'b1;
      if (ci{n} == {Cp - 1}) begin ci{n} <= 0; cn{n} <= cn{n} + 1'b1; end else ci{n} <= ci{n} + 1'b1;
    end
  end
  reg v{n}_1 = 0, v{n}_2 = 0, v{n}_3 = 0;
  reg f{n}_1 = 0, f{n}_2 = 0;
  reg e{n}_1 = 0, e{n}_2 = 0, e{n}_3 = 0, e{n}_4 = 0;
  reg l{n}_1 = 0, l{n}_2 = 0, l{n}_3 = 0, l{n}_4 = 0;
  reg [{nb - 1}:0] n{n}_1 = 0, n{n}_2 = 0, n{n}_3 = 0, n{n}_4 = 0;
  reg dn{n} = 1'b0;                 // katman bitti (cikis kayitlari yazildi)
  always @(posedge ap_clk) begin
    v{n}_1 <= i{n}; f{n}_1 <= i{n} && ci{n} == 0; e{n}_1 <= i{n} && ci{n} == {Cp - 1}; l{n}_1 <= i{n} && c{n} == {C - 1}; n{n}_1 <= cn{n};
    v{n}_2 <= v{n}_1; f{n}_2 <= f{n}_1; e{n}_2 <= e{n}_1; l{n}_2 <= l{n}_1; n{n}_2 <= n{n}_1;
    v{n}_3 <= v{n}_2; e{n}_3 <= v{n}_2 && e{n}_2; l{n}_3 <= l{n}_2; n{n}_3 <= n{n}_2;
    e{n}_4 <= e{n}_3; l{n}_4 <= e{n}_3 && l{n}_3; n{n}_4 <= n{n}_3;
    dn{n} <= ap_rst ? 1'b0 : l{n}_4;
  end
  wire signed [8:0] sel{n} [0:{pp - 1}];
  generate for (q = 0; q < {pp}; q = q + 1) begin : sel{n}g
    assign sel{n}[q] = in{n}[q * {Cp} + ci{n}];
  end endgenerate
  wire signed [{i['wP'] - 1}:0] kp{n} [0:{S - 1}];
  generate for (s = 0; s < {S}; s = s + 1) begin : k{n}
    reg signed [7:0] a = 0;
    reg signed [8:0] b = 0;
    (* use_dsp = "yes" *) reg signed [16:0] m = 0;
    (* use_dsp = "yes" *) reg signed [{i['wP'] - 1}:0] p = 0;
    reg signed [{i['wP'] - 1}:0] cap = 0;
    always @(posedge ap_clk) begin
      a <= w{n}rom(s, c{n}); b <= sel{n}[s % {pp}];
      m <= a * b;
      if (v{n}_2) p <= (f{n}_2 ? 0 : p) + m;
      if (e{n}_3) cap <= p;
    end
    assign kp{n}[s] = cap;
  end endgenerate""")
        # 5. asama: grup basina parca toplami + sapma + son islem
        Lv.append(f"""  generate for (s = 0; s < {i['M'] // g}; s = s + 1) begin : t{n}
    wire signed [{i['wT'] - 1}:0] top = {" + ".join(f"kp{n}[s * {pp} + {q}]" for q in range(pp))};
    wire signed [{i['wA'] - 1}:0] acc = (top <<< {i['p']['sh_acc']}) + b{n}rom(s * {g} + n{n}_4);""")
        if i["relu"]:
            sh = i["p"]["F"] - i["p"]["Fo"]
            Lv.append(f"""    wire signed [{i['wA'] - 1}:0] yv = (acc + {sv(1 << (sh - 1), i['wA'])}) >>> {sh};
    wire [7:0] hv = (acc <= 0) ? 8'd0 : (yv > {i['wA']}'sd255) ? 8'd255 : yv[7:0];
    for (r = 0; r < {g}; r = r + 1) begin : hr
      reg [7:0] h = 8'd0;
      always @(posedge ap_clk) if (e{n}_4 && n{n}_4 == r) h <= hv;
      assign h{n}[s * {g} + r] = h;
    end
  end endgenerate""")
        else:
            Lv.append(f"""    wire signed [31:0] ov = acc <<< {16 - i['p']['F']};
  end endgenerate""")
            for o in range(A):
                Lv.append(f"  always @(posedge ap_clk) if (e{n}_4 && n{n}_4 == {o % g}) {out}_{o} <= t{n}[{o // g}].ov;")
    Lv.append(f"""
  always @(posedge ap_clk) begin
    if (ap_rst) busy <= 1'b0;
    else if (basla) busy <= 1'b1;
    else if (dn{L}) busy <= 1'b0;
  end
  assign ap_done = dn{L};""")
    Lv.append("".join(f"\n  assign {out}_{o}_ap_vld = dn{L};" for o in range(A)))
    Lv.append("endmodule\n")
    return "\n".join(Lv), dsp, info


def dogrula(P, n, yol, mod):
    D, A, L = P[0]["W"].shape[1], P[-1]["W"].shape[0], len(P)
    out = f"layer{2 * L}_out"
    rng = np.random.default_rng(5)
    q = rng.integers(-128, 128, size=(n, D))
    m = min(n, 2 ** D)
    q[:m] = np.array([[[-128, 127][(i >> b) & 1] for b in range(D)] for i in range(m)])
    q[m:m + 64] = rng.choice([-128, -127, 0, 126, 127], size=(min(64, max(0, n - m)), D))
    ref = gk.forward_int(P, q) * (1 << (16 - P[-1]["F"]))
    assert np.abs(ref).max() < 2 ** 31
    tmp = tempfile.mkdtemp()
    with open(os.path.join(tmp, "girdi.hex"), "w") as f:
        for r in q:
            f.write("".join(f"{int(v) & 0xFF:02x}" for v in r[::-1]) + "\n")
    with open(os.path.join(tmp, "beklenen.hex"), "w") as f:
        for r in ref:
            f.write(" ".join(f"{int(v) & 0xFFFFFFFF:08x}" for v in r) + "\n")
    tb = f"""`timescale 1ns/1ps
module tb;
  reg clk = 0, rst = 1, start = 0;
  reg [{8 * D - 1}:0] inp = 0;
  wire done, idle, ready;
  wire [31:0] o [0:{A - 1}];
  wire [{A - 1}:0] vld;
  {mod} dut (.ap_clk(clk), .ap_rst(rst), .ap_start(start), .ap_done(done), .ap_idle(idle), .ap_ready(ready),
    .input_1(inp), .input_1_ap_vld(start){"".join(f", .{out}_{j}(o[{j}]), .{out}_{j}_ap_vld(vld[{j}])" for j in range(A))});
  always #5 clk = ~clk;
  reg [{8 * D - 1}:0] G [0:{n - 1}];
  reg [31:0] E [0:{n * A - 1}];
  integer k, j, hata = 0, lat, lmin = 100000, lmax = 0;
  initial begin
    $readmemh("{tmp}/girdi.hex", G);
    $readmemh("{tmp}/beklenen.hex", E);
    repeat (3) @(posedge clk); rst <= 0;
    for (k = 0; k < {n}; k = k + 1) begin
      @(posedge clk); inp <= G[k]; start <= 1;
      @(posedge clk); while (!ready) @(posedge clk);
      start <= 0; lat = 0;
      while (!done) begin @(posedge clk); lat = lat + 1; end
      if (lat < lmin) lmin = lat; if (lat > lmax) lmax = lat;
      for (j = 0; j < {A}; j = j + 1) if (o[j] !== E[k * {A} + j]) begin
        hata = hata + 1;
        if (hata < 5) $display("HATA vektor %0d puan %0d: %h beklenen %h", k, j, o[j], E[k * {A} + j]);
      end
      if (!(&vld)) begin hata = hata + 1; $display("HATA ap_vld"); end
    end
    $display("CEKIRDEK_SONUC {mod}: %0d vektor, %0d hata, gecikme %0d-%0d cevrim (ap_ready'den ap_done'a) -> %s",
             {n}, hata, lmin, lmax, hata == 0 ? "GECTI" : "KALDI");
    $finish;
  end
endmodule
"""
    open(os.path.join(tmp, "tb.v"), "w").write(tb)
    subprocess.run(["iverilog", "-g2012", "-o", os.path.join(tmp, "sim"), os.path.join(tmp, "tb.v"), yol], check=True)
    r = subprocess.run(["vvp", "-n", os.path.join(tmp, "sim")], capture_output=True, text=True, check=True)
    print(r.stdout.strip())
    return "GECTI" in r.stdout


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--net", required=True, help="data/klasik/<net>.json")
    ap.add_argument("--tag", required=True)
    ap.add_argument("--kat", nargs="+", required=True, help="katman basina g,p")
    ap.add_argument("--dogrula", type=int, default=0)
    a = ap.parse_args()
    d, P = plan(a.net)
    kat = [tuple(int(v) for v in s.split(",")) for s in a.kat]
    mod = f"hk_{a.tag}"
    v, dsp, info = core(P, kat, mod)
    os.makedirs("hw/ip/pbv", exist_ok=True)
    yol = f"hw/ip/pbv/{mod}.v"
    open(yol, "w").write(v)
    print(f"{yol}: {a.net}, katmanlar {[(i['S'], i['C']) for i in info]} (serit, cevrim), DSP {dsp}")
    if a.dogrula:
        sys.exit(0 if dogrula(P, a.dogrula, yol, mod) else 1)


if __name__ == "__main__":
    main()
