"""Pendubot (6 Nm) 8 bit 64 noronlu MLP icin ELLE YAZILMIS cekirdek (hls4ml'e B plani): carpmalar DSP48'de, zaman
paylasimli, agirliklar sabit ROM (LUT). Portlar hls4ml cekirdegiyle (hk_<etiket>, ap_ctrl_hs + ap_vld) birebir; yani
gen/gen_pbk.py kabugu, testbench'i, hw/pbk.tcl ve sw/pbk_test.c degismeden kullanilir (etiket pb_64_v).
Hesap gen_klasik_c.forward_int ile ayni (tamsayi, birebir):
  1. katman: acc = sum_i W1[n][i] x_i + B1[n] (kesir 10); h = min(255, (max(acc, 0) + 32) >> 6)
  2. katman: s = (sum_k W2[o][k] h_k) << 2 + B2[o] (kesir 10); cikis ap_fixed<32,16> ham = s << 6
Mimari (--g1 2 --p2 4 varsayilan):
  1. katman: 64 / g1 = 32 serit, her serit g1 noronu sirayla hesaplar (g1 * 6 = 12 cevrim), serit basina 1 DSP
  2. katman: 9 * p2 = 36 serit, her serit bir noronun 64 / p2 = 16 girisini toplar (16 cevrim), serit basina 1 DSP;
             sonra noron basina p2 kismi toplamin agaci
  boru hatti: ROM/giris secimi -> A/B kaydi -> M (carpim) -> P (birikec)
Toplam DSP 32 + 36 = 68 (cipte 80). Gecikme sabit; testbench ve cikti satiri soyler.
Kullanim: python gen/gen_mlp_v.py [--g1 2 --p2 4] [--dogrula 20000]
  -> hw/ip/pbv/hk_pb_64_v.v ; --dogrula N: iverilog ile N rastgele giris (uc degerler dahil) forward_int'e karsi.
Baska tek gizli katmanli 8 bit ag (ayni nicemleme kurali, plan() denetler): --net <data/klasik adi> --tag <etiket>
  --cikti <klasor>, ornek swing-up: --net swingup_K-16_b8_s0 --tag su_16_v --g1 1 --p2 8 --cikti hw/ip/suv"""
import argparse, json, os, subprocess, sys, tempfile
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_klasik_c as gk

NET = "pendubot_t6_K-64_b8_m_s0"
TAG = "pb_64_v"
MOD = f"hk_{TAG}"


def plan():
    d = json.load(open(f"data/klasik/{NET}.json"))
    P = gk.plan(d)
    p1, p2 = P
    assert p1["relu"] and not p2["relu"] and p1["sh_acc"] == 0 and p1["sh_b"] == 0 and p2["sh_b"] == 0
    assert p1["F"] - p1["Fo"] == 6 and p1["amax"] == 255 and P[-1]["F"] == 10
    return d, P


def sv(v, w):
    """isaretli sabit, Verilog: -5 -> -8'sd5"""
    return f"-{w}'sd{-int(v)}" if v < 0 else f"{w}'sd{int(v)}"


def core(P, g1, p2):
    l1, l2 = P
    W1, B1, W2, B2 = l1["W"], l1["B"], l2["W"], l2["B"]
    N1, D = W1.shape          # Pendubot 64, 6
    A, N2 = W2.shape          # Pendubot 9, 64
    assert N1 % g1 == 0 and N2 % p2 == 0
    S1, C1 = N1 // g1, g1 * D             # serit, cevrim
    S2, C2 = A * p2, N2 // p2
    cb1, cb2 = max(1, (C1 - 1).bit_length()), max(1, (C2 - 1).bit_length())
    nb1 = max(1, (g1 - 1).bit_length())
    sh2 = l2["sh_acc"]
    L = [f"""// Otomatik uretildi: gen/gen_mlp_v.py. Elle degistirmeyin.
// {NET}: {D} -> {N1} (ReLU, ap_ufixed<8,4>) -> {A}, elle yazilmis cekirdek, hls4ml {MOD} ile ayni portlar.
// 1. katman {S1} serit x {C1} cevrim, 2. katman {S2} serit x {C2} cevrim; DSP {S1 + S2}.
module {MOD} (
  input wire ap_clk, input wire ap_rst, input wire ap_start,
  output wire ap_done, output wire ap_idle, output wire ap_ready,
  input wire [{8 * D - 1}:0] input_1, input wire input_1_ap_vld"""]
    L[-1] += "".join(f",\n  output reg [31:0] layer4_out_{o} = 32'd0, output wire layer4_out_{o}_ap_vld" for o in range(A))
    L.append(");")
    # ROM fonksiyonlari
    L.append(f"""
  function signed [7:0] w1rom(input integer s, input integer c);   // serit s, cevrim c: noron s*{g1} + c/{D}, giris c%{D}
    begin
      case (s * {C1} + c)""")
    for s in range(S1):
        for c in range(C1):
            v = int(W1[s * g1 + c // D, c % D])
            L.append(f"        {s * C1 + c}: w1rom = {sv(v, 8)};")
    L.append("""        default: w1rom = 8'sd0;
      endcase
    end
  endfunction""")
    L.append(f"""
  function signed [15:0] b1rom(input integer n);
    begin
      case (n)""")
    for n in range(N1):
        L.append(f"        {n}: b1rom = {sv(int(B1[n]), 16)};")
    L.append("""        default: b1rom = 16'sd0;
      endcase
    end
  endfunction""")
    L.append(f"""
  function signed [7:0] w2rom(input integer s, input integer c);  // serit s: noron s/{p2}, giris (s%{p2})*{C2} + c
    begin
      case (s * {C2} + c)""")
    for s in range(S2):
        o, q = s // p2, s % p2
        for c in range(C2):
            L.append(f"        {s * C2 + c}: w2rom = {sv(int(W2[o, q * C2 + c]), 8)};")
    L.append("""        default: w2rom = 8'sd0;
      endcase
    end
  endfunction""")
    L.append(f"""
  function signed [31:0] b2rom(input integer o);
    begin
      case (o)""")
    for o in range(A):
        L.append(f"        {o}: b2rom = {sv(int(B2[o]), 32)};")
    L.append("""        default: b2rom = 32'sd0;
      endcase
    end
  endfunction""")
    # kontrol
    L.append(f"""
  // ---- kontrol ----
  reg busy = 1'b0;
  assign ap_idle = ~busy;
  assign ap_ready = ap_start & input_1_ap_vld & ~busy;
  reg signed [7:0] x [0:{D - 1}];
  integer i;
  reg i1 = 1'b0;                 // 1. katman veri veriliyor
  reg [{cb1}:0] c1 = 0;
  reg i2 = 1'b0;                 // 2. katman veri veriliyor
  reg [{cb2}:0] c2 = 0;
  // 1. katman boru hatti kontrolu: asama 1 (A/B), 2 (M), 3 (P), 4 (yeniden olcekleme)
  reg v1_1 = 0, v1_2 = 0, v1_3 = 0;
  reg f1_1 = 0, f1_2 = 0;        // noronun ilk carpimi
  reg e1_1 = 0, e1_2 = 0, e1_3 = 0;   // noronun son carpimi
  reg [{nb1}:0] n1_1 = 0, n1_2 = 0, n1_3 = 0;   // serit icindeki noron
  reg son1_1 = 0, son1_2 = 0, son1_3 = 0, son1_4 = 0;   // katmanin son carpimi
  // 2. katman: asama 1 (A/B), 2 (M), 3 (P), 4 (ciftler), 5 (toplam), 6 (cikis)
  reg v2_1 = 0, v2_2 = 0;
  reg f2_1 = 0, f2_2 = 0;
  reg son2_1 = 0, son2_2 = 0, son2_3 = 0, son2_4 = 0, son2_5 = 0, son2_6 = 0;
  assign ap_done = son2_6;""")
    L.append("".join(f"\n  assign layer4_out_{o}_ap_vld = son2_6;" for o in range(A)))
    L.append(f"""
  wire [7:0] h [0:{N1 - 1}];      // ReLU cikisi, ap_ufixed<8,4> (tamsayi 0..255); her eleman tek seridin kaydi
  always @(posedge ap_clk) begin
    if (ap_rst) begin
      busy <= 1'b0; i1 <= 1'b0; i2 <= 1'b0; c1 <= 0; c2 <= 0;
    end else begin
      if (ap_start && input_1_ap_vld && !busy) begin
        for (i = 0; i < {D}; i = i + 1) x[i] <= input_1[8*i +: 8];
        busy <= 1'b1; i1 <= 1'b1; c1 <= 0;
      end
      if (i1) begin
        if (c1 == {C1 - 1}) i1 <= 1'b0;
        c1 <= c1 + 1'b1;
      end
      if (son1_4) begin i2 <= 1'b1; c2 <= 0; end
      if (i2) begin
        if (c2 == {C2 - 1}) i2 <= 1'b0;
        c2 <= c2 + 1'b1;
      end
      if (son2_6) busy <= 1'b0;
    end
  end
  always @(posedge ap_clk) begin
    v1_1 <= i1; f1_1 <= i1 && (c1 % {D} == 0); e1_1 <= i1 && (c1 % {D} == {D - 1}); n1_1 <= c1 / {D};
    son1_1 <= i1 && (c1 == {C1 - 1});
    v1_2 <= v1_1; f1_2 <= f1_1; e1_2 <= e1_1; n1_2 <= n1_1; son1_2 <= son1_1;
    v1_3 <= v1_2; e1_3 <= e1_2; n1_3 <= n1_2; son1_3 <= son1_2; son1_4 <= son1_3;
    v2_1 <= i2; f2_1 <= i2 && (c2 == 0); son2_1 <= i2 && (c2 == {C2 - 1});
    v2_2 <= v2_1; f2_2 <= f2_1; son2_2 <= son2_1; son2_3 <= son2_2; son2_4 <= son2_3; son2_5 <= son2_4;
    son2_6 <= son2_5;
  end

  // ---- 1. katman: {S1} serit ----
  wire signed [7:0] xs = x[c1 % {D}];
  genvar s, q;
  generate for (s = 0; s < {S1}; s = s + 1) begin : k1
    reg signed [7:0] a = 0, b = 0;
    (* use_dsp = "yes" *) reg signed [15:0] m = 0;
    (* use_dsp = "yes" *) reg signed [19:0] p = 0;
    always @(posedge ap_clk) begin
      a <= w1rom(s, c1); b <= xs;
      m <= a * b;
      if (v1_2) p <= (f1_2 ? b1rom(s * {g1} + n1_2) : p) + m;
    end
    wire [7:0] rq = (p <= 0) ? 8'd0 : (((p + 20'sd32) >>> 6) > 20'sd255) ? 8'd255 : ((p + 20'sd32) >>> 6);
    for (q = 0; q < {g1}; q = q + 1) begin : hn
      reg [7:0] r = 8'd0;
      always @(posedge ap_clk) if (v1_3 && e1_3 && n1_3 == q) r <= rq;
      assign h[s * {g1} + q] = r;
    end
  end endgenerate

  // ---- 2. katman: {S2} serit ({A} noron x {p2} parca) ----
  wire [7:0] hs [0:{p2 - 1}];
  generate for (q = 0; q < {p2}; q = q + 1) begin : hsec
    assign hs[q] = h[q * {C2} + c2];
  end endgenerate
  wire signed [{8 + 9 + cb2 + 1}:0] pk [0:{S2 - 1}];
  generate for (s = 0; s < {S2}; s = s + 1) begin : k2
    reg signed [7:0] a = 0;
    reg signed [8:0] b = 0;
    (* use_dsp = "yes" *) reg signed [16:0] m = 0;
    (* use_dsp = "yes" *) reg signed [{8 + 9 + cb2 + 1}:0] p = 0;
    always @(posedge ap_clk) begin
      a <= w2rom(s, c2); b <= {{1'b0, hs[s % {p2}]}};
      m <= a * b;
      if (v2_2) p <= (f2_2 ? 0 : p) + m;
    end
    assign pk[s] = p;
  end endgenerate
  // noron basina kismi toplam agaci, sapma, olcek
  wire signed [31:0] t2w [0:{A - 1}];
  generate for (s = 0; s < {A}; s = s + 1) begin : top
    reg signed [31:0] t1 [0:{(p2 + 1) // 2 - 1}];
    reg signed [31:0] t2 = 0;
    integer j;
    always @(posedge ap_clk) begin
      for (j = 0; j < {(p2 + 1) // 2}; j = j + 1)
        t1[j] <= pk[s * {p2} + 2 * j] + ((2 * j + 1 < {p2}) ? pk[s * {p2} + 2 * j + 1] : 0);
      t2 <= {" + ".join(f"t1[{j}]" for j in range((p2 + 1) // 2))};
    end
    assign t2w[s] = t2;
  end endgenerate
  always @(posedge ap_clk) begin
    if (son2_5) begin""")
    for o in range(A):
        L.append(f"      layer4_out_{o} <= ((t2w[{o}] <<< {sh2}) + b2rom({o})) <<< {16 - P[-1]['F']};")
    L.append("""    end
  end
endmodule
""")
    return "\n".join(L)


def dogrula(P, n, g1, p2, yol):
    rng = np.random.default_rng(5)
    D = P[0]["W"].shape[1]
    q = rng.integers(-128, 128, size=(n, D))
    nu = min(64, 1 << D)
    q[:nu] = np.array([[[-128, 127][(i >> b) & 1] for b in range(D)] for i in range(nu)])   # uc degerler
    q[64:128] = rng.choice([-128, -127, 0, 126, 127], size=(64, D))
    ref = gk.forward_int(P, q) * (1 << (16 - P[-1]["F"]))
    assert np.abs(ref).max() < 2 ** 31
    tmp = tempfile.mkdtemp()
    with open(os.path.join(tmp, "girdi.hex"), "w") as f:
        for r in q:
            f.write("".join(f"{int(v) & 0xFF:02x}" for v in r[::-1]) + "\n")
    with open(os.path.join(tmp, "beklenen.hex"), "w") as f:
        for r in ref:
            f.write(" ".join(f"{int(v) & 0xFFFFFFFF:08x}" for v in r) + "\n")
    A = ref.shape[1]
    tb = f"""`timescale 1ns/1ps
module tb;
  reg clk = 0, rst = 1, start = 0;
  reg [{8 * D - 1}:0] inp = 0;
  wire done, idle, ready;
  wire [31:0] o [0:{A - 1}];
  wire [{A - 1}:0] vld;
  {MOD} dut (.ap_clk(clk), .ap_rst(rst), .ap_start(start), .ap_done(done), .ap_idle(idle), .ap_ready(ready),
    .input_1(inp), .input_1_ap_vld(start){"".join(f", .layer4_out_{j}(o[{j}]), .layer4_out_{j}_ap_vld(vld[{j}])" for j in range(A))});
  always #5 clk = ~clk;
  reg [{8 * D - 1}:0] G [0:{n - 1}];
  reg [31:0] E [0:{n * A - 1}];
  integer k, j, hata = 0, lat, lmin = 1000, lmax = 0;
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
    $display("CEKIRDEK_SONUC {MOD}: %0d vektor, %0d hata, gecikme %0d-%0d cevrim (ap_ready'den ap_done'a) -> %s",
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
    global NET, TAG, MOD
    ap = argparse.ArgumentParser()
    ap.add_argument("--g1", type=int, default=2)
    ap.add_argument("--p2", type=int, default=4)
    ap.add_argument("--dogrula", type=int, default=0)
    ap.add_argument("--net", default=NET)
    ap.add_argument("--tag", default=TAG)
    ap.add_argument("--cikti", default="hw/ip/pbv")
    a = ap.parse_args()
    NET, TAG, MOD = a.net, a.tag, f"hk_{a.tag}"
    d, P = plan()
    os.makedirs(a.cikti, exist_ok=True)
    yol = f"{a.cikti}/{MOD}.v"
    open(yol, "w").write(core(P, a.g1, a.p2))
    N1, A = P[0]["W"].shape[0], P[1]["W"].shape[0]
    print(f"{yol}: g1 {a.g1}, p2 {a.p2}, DSP {N1 // a.g1 + A * a.p2}")
    if a.dogrula:
        sys.exit(0 if dogrula(P, a.dogrula, a.g1, a.p2, yol) else 1)


if __name__ == "__main__":
    main()
