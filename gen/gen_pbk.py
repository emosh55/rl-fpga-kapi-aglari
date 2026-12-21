"""Pendubot (6 Nm) 8 bit 64 noronlu ag icin hls4ml cekirdegi (gen/hls4ml_cevir.py --proje auto --cesit ..., ust modul
hk_<etiket>) etrafinda AXI-Lite kabugu, testbench, bulut icin davranissal sahte cekirdek ve kart tablosu.
gen/gen_hk.py ile ayni el sikisma; farklar: 9 eylem (eylem 4 bit), 9 puan, argmax 4 asamali boru hatti (her asamada
bir 32 bit karsilastirma; 100 MHz icin).
Kayit haritasi:
  0x00, 0x04  giris kelimeleri: nicemli girisler q_i (ap_fixed<8,3>, int8), kelime k'nin bayt j'si = q_(4k+j) (D=6, W=2);
              0x04'un yazilmasi hesabi baslatir
  0x10        cikis: bit 31 gecerli, bit 3:0 eylem (argmax, esitlikte en kucuk indeks, isaretli karsilastirma)
  0x14        PL cevrim sayaci (son kelimeden gecerliye kadar)
  0x18-0x38   puan 0..8: cekirdegin ham ap_fixed<32,16> cikisi (gercek deger * 2^16)
Altin vektorler: 200 esik araligindan rastgele (+ uc durumlar) ve 200 kapali dongu yorungesinden (gen/gen_pb_kart.py ile
ayni Python oyunu), puanlar gen_klasik_c.forward_int ile (hls4ml C benzetimiyle birebir).
Kullanim: python gen/gen_pbk.py --tag pb_64_r12r16  -> hw/ip/pbk/, hw/tb/, gen/out/pbk/
Baska ag (ayni kabuk ve kart programi): python gen/gen_pbk.py --tag pb_6432_v --net pendubot_t6r_K-64x32_b8_m_s0
  --kart gen/out/pbg --out gen/out/pbk_pb_6432_v   (kart paketi gen/gen_pb_kart.py --out gen/out/pbg ile; ag orada
  k indeksli olmali ve kapali dongunun ana agi (pb_pol[0]) olmali)"""
import argparse, json, os, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "train"))
import gen_klasik_c as gk
import gen_pb_kart as gp
import pendubot as pb

NET = "pendubot_t6_K-64_b8_m_s0"
BASE = 0x43C00000
N_RAND, N_YOR = 200, 200


def k_indeksi(kart, d):
    """kart paketinin klasik_table.h satir sirasi = k (gen_klasik_c.main sirasi)."""
    satir = [l for l in open(f"{kart}/klasik/klasik_table.h") if l.lstrip().startswith('{"')]
    ad = f'{{"{gk.NAMES[d["task"]]}", "{d["net_id"]}",'
    k = [i for i, l in enumerate(satir) if l.lstrip().startswith(ad)]
    assert len(k) == 1, f"{ad} kart paketinde {len(k)} kez var ({kart})"
    veri = open(f"{kart}/pb_data.h").read()
    ilk = veri.split("pb_pol[PB_N_POL] = {", 1)[1].lstrip().split("\n", 1)[0]   # pb_pol[0] satiri
    assert ilk.startswith(f'{{"{d["net_id"].rsplit("_s", 1)[0].replace("K-", "", 1)}", {k[0]},'), \
        f"ag kart paketinin kapali dongu ana agi (pb_pol[0]) degil: {ilk}"
    return k[0]


def info(kart=None):
    d = json.load(open(f"data/klasik/{NET}.json"))
    P = gk.plan(d)
    D, A = len(d["input"]["mu"]), d["layers"][-1]["n_out"]
    assert P[-1]["F"] <= 16 and A <= 16 and D <= 8
    return dict(d=d, P=P, D=D, A=A, W=(8 * D + 31) // 32, F=P[-1]["F"], out=f"layer{2 * len(d['layers'])}_out",
                k=gp.AGLAR.index(NET) if kart is None else k_indeksi(kart, d))


def golden(it):
    d, D = it["d"], it["D"]
    rng = np.random.default_rng(11)
    ad = gk.NAMES[d['task']]
    T = np.asarray(json.load(open(f"data/thresholds_{gk.ESIK_ADI.get(ad, ad)}_k16.json"))["thresholds"], np.float32)
    lo, hi = T[:, 0], T[:, -1]
    X = (lo - 0.1 * (hi - lo) + 1.2 * (hi - lo) * rng.random((N_RAND, D))).astype(np.float32)
    mu, sd = np.float32(d["input"]["mu"]), np.float32(d["input"]["std"])
    X[0], X[1], X[2] = mu + sd * np.float32(10), mu - sd * np.float32(10), mu    # doyma +, doyma -, q = 0
    # kapali dongu yorungesinden (ana ag, ilk 20 test bolumu, her 50 adimda bir)
    x0s = []
    for s in gp.TEST[:20]:
        e = pb.Pendubot(tmax=gp.TMAX); e.reset(seed=s); x0s.append(e.state)
    _, _, _, _, Y = gp.oyna(gp.politika(d), x0s)
    Xy = np.stack([pb.obs_of(tuple(Y[i, t])) for i in range(20) for t in range(0, 1000, 100)][:N_YOR // 2])
    Xy = np.concatenate([Xy, np.stack([pb.obs_of(tuple(Y[i, t])) for i in range(20) for t in range(50, 1000, 100)])])[:N_YOR]
    X = np.concatenate([X, Xy.astype(np.float32)])
    q = gk.quant_input(d, X)
    h = gk.forward_int(it["P"], q)
    raw = h * (1 << (16 - it["F"]))
    assert np.all(np.abs(raw) < 2 ** 31)
    act = np.argmax(h, 1)
    words = np.zeros((len(X), it["W"]), np.uint64)
    for j in range(D):
        words[:, j // 4] |= (q[:, j].astype(np.int64) & 0xFF).astype(np.uint64) << np.uint64(8 * (j % 4))
    return X, words.astype(np.uint32), raw.astype(np.int64), act, lo, hi


AXI_PORTS = """  (* X_INTERFACE_INFO = "xilinx.com:signal:clock:1.0 s_axi_aclk CLK" *)
  (* X_INTERFACE_PARAMETER = "ASSOCIATED_BUSIF S_AXI, ASSOCIATED_RESET s_axi_aresetn" *)
  input  wire        s_axi_aclk,
  (* X_INTERFACE_INFO = "xilinx.com:signal:reset:1.0 s_axi_aresetn RST" *)
  (* X_INTERFACE_PARAMETER = "POLARITY ACTIVE_LOW" *)
  input  wire        s_axi_aresetn,
  (* X_INTERFACE_INFO = "xilinx.com:interface:aximm:1.0 S_AXI AWADDR" *)
  (* X_INTERFACE_PARAMETER = "PROTOCOL AXI4LITE, DATA_WIDTH 32" *)
  input  wire [5:0]  s_axi_awaddr,
  (* X_INTERFACE_INFO = "xilinx.com:interface:aximm:1.0 S_AXI AWPROT" *)
  input  wire [2:0]  s_axi_awprot,
  (* X_INTERFACE_INFO = "xilinx.com:interface:aximm:1.0 S_AXI AWVALID" *)
  input  wire        s_axi_awvalid,
  (* X_INTERFACE_INFO = "xilinx.com:interface:aximm:1.0 S_AXI AWREADY" *)
  output reg         s_axi_awready,
  (* X_INTERFACE_INFO = "xilinx.com:interface:aximm:1.0 S_AXI WDATA" *)
  input  wire [31:0] s_axi_wdata,
  (* X_INTERFACE_INFO = "xilinx.com:interface:aximm:1.0 S_AXI WSTRB" *)
  input  wire [3:0]  s_axi_wstrb,
  (* X_INTERFACE_INFO = "xilinx.com:interface:aximm:1.0 S_AXI WVALID" *)
  input  wire        s_axi_wvalid,
  (* X_INTERFACE_INFO = "xilinx.com:interface:aximm:1.0 S_AXI WREADY" *)
  output reg         s_axi_wready,
  (* X_INTERFACE_INFO = "xilinx.com:interface:aximm:1.0 S_AXI BRESP" *)
  output wire [1:0]  s_axi_bresp,
  (* X_INTERFACE_INFO = "xilinx.com:interface:aximm:1.0 S_AXI BVALID" *)
  output reg         s_axi_bvalid,
  (* X_INTERFACE_INFO = "xilinx.com:interface:aximm:1.0 S_AXI BREADY" *)
  input  wire        s_axi_bready,
  (* X_INTERFACE_INFO = "xilinx.com:interface:aximm:1.0 S_AXI ARADDR" *)
  input  wire [5:0]  s_axi_araddr,
  (* X_INTERFACE_INFO = "xilinx.com:interface:aximm:1.0 S_AXI ARPROT" *)
  input  wire [2:0]  s_axi_arprot,
  (* X_INTERFACE_INFO = "xilinx.com:interface:aximm:1.0 S_AXI ARVALID" *)
  input  wire        s_axi_arvalid,
  (* X_INTERFACE_INFO = "xilinx.com:interface:aximm:1.0 S_AXI ARREADY" *)
  output reg         s_axi_arready,
  (* X_INTERFACE_INFO = "xilinx.com:interface:aximm:1.0 S_AXI RDATA" *)
  output reg  [31:0] s_axi_rdata,
  (* X_INTERFACE_INFO = "xilinx.com:interface:aximm:1.0 S_AXI RRESP" *)
  output wire [1:0]  s_axi_rresp,
  (* X_INTERFACE_INFO = "xilinx.com:interface:aximm:1.0 S_AXI RVALID" *)
  output reg         s_axi_rvalid,
  (* X_INTERFACE_INFO = "xilinx.com:interface:aximm:1.0 S_AXI RREADY" *)
  input  wire        s_axi_rready"""


def argmax_tree(A):
    """Asama listesi: her asama [(sol, sag) | (tek,)] indeks ciftleri; sol indeksler sagdan kucuk (esitlikte sol)."""
    n, st = A, []
    while n > 1:
        st.append([(2 * j, 2 * j + 1) if 2 * j + 1 < n else (2 * j,) for j in range((n + 1) // 2)])
        n = (n + 1) // 2
    return st


def wrapper(it, tag, mod):
    A, W, D, out = it["A"], it["W"], it["D"], it["out"]
    st = argmax_tree(A)
    L = []
    L.append(f"""// Otomatik uretildi: gen/gen_pbk.py. Elle degistirmeyin.
// AXI-Lite kabugu: {NET} (D={D}, {A} eylem, W={W}) cekirdegi {mod} (hls4ml, Vitis HLS 2024.1).
// Kayit haritasi gen/gen_pbk.py basinda. Son giris kelimesi -> ap_start (ap_ready gorulene kadar) -> her cikisin ap_vld'si
// yakalanir -> hepsi gelince {len(st)} asamali argmax -> 0x10 gecerli.
`timescale 1ns/1ps
module axi_pbk_{tag} (
{AXI_PORTS}
);
  localparam W = {W};
  localparam A = {A};
  assign s_axi_bresp = 2'b00;
  assign s_axi_rresp = 2'b00;

  reg [31:0] inw0 = 32'd0, inw1 = 32'd0;
  reg [31:0] outreg = 32'd0, cnt = 32'd0;
  reg [{A - 1}:0] got = {A}'d0;
  reg start_pend = 1'b0, busy = 1'b0;
  reg aw_hold = 1'b0, w_hold = 1'b0;
  reg [5:0] awaddr_q = 6'd0;
  reg [31:0] wdata_q = 32'd0;
  reg [3:0] wstrb_q = 4'd0;
  reg [{len(st)}:0] p = 0;   // argmax boru hatti gecerli bitleri (p[0]: puanlar hazir)""")
    L.append("\n".join(f"  reg signed [31:0] s{j} = 0;" for j in range(A)))
    for k, stage in enumerate(st, 1):
        L.append("\n".join(f"  reg signed [31:0] v{k}_{j} = 0; reg [3:0] i{k}_{j} = 4'd0;" for j in range(len(stage))))
    L.append("\n  // cekirdek\n  wire ap_done, ap_idle, ap_ready;")
    L.append("\n".join(f"  wire [31:0] o{j}; wire o{j}_vld;" for j in range(A)))
    ports = "".join(f",\n    .{out}_{j}(o{j}), .{out}_{j}_ap_vld(o{j}_vld)" for j in range(A))
    L.append(f"""  wire [63:0] inbits = {{inw1, inw0}};
  {mod} core (
    .ap_clk(s_axi_aclk), .ap_rst(~s_axi_aresetn), .ap_start(start_pend),
    .ap_done(ap_done), .ap_idle(ap_idle), .ap_ready(ap_ready),
    .input_1(inbits[{8 * D - 1}:0]), .input_1_ap_vld(start_pend){ports}
  );

  // argmax boru hatti (isaretli; sag yalnizca kesin buyukse secilir -> esitlikte en kucuk indeks)
  always @(posedge s_axi_aclk) begin""")
    prev_v = [f"s{j}" for j in range(A)]
    prev_i = [f"4'd{j}" for j in range(A)]
    for k, stage in enumerate(st, 1):
        for j, c in enumerate(stage):
            if len(c) == 2:
                a, b = c
                L.append(f"    v{k}_{j} <= ({prev_v[b]} > {prev_v[a]}) ? {prev_v[b]} : {prev_v[a]};"
                         f" i{k}_{j} <= ({prev_v[b]} > {prev_v[a]}) ? {prev_i[b]} : {prev_i[a]};")
            else:
                L.append(f"    v{k}_{j} <= {prev_v[c[0]]}; i{k}_{j} <= {prev_i[c[0]]};")
        prev_v = [f"v{k}_{j}" for j in range(len(stage))]
        prev_i = [f"i{k}_{j}" for j in range(len(stage))]
    best = prev_i[0]
    cap = "\n".join(f"      if (busy && o{j}_vld) begin s{j} <= o{j}; got[{j}] <= 1'b1; end" for j in range(A))
    L.append(f"""  end

  integer b;
  reg [31:0] word;
  reg [3:0] idx;
  always @(posedge s_axi_aclk) begin
    if (!s_axi_aresetn) begin
      s_axi_awready <= 1'b0; s_axi_wready <= 1'b0; s_axi_bvalid <= 1'b0;
      aw_hold <= 1'b0; w_hold <= 1'b0;
      inw0 <= 32'd0; inw1 <= 32'd0; outreg <= 32'd0; cnt <= 32'd0;
      got <= {A}'d0; start_pend <= 1'b0; busy <= 1'b0; p <= 0;
    end else begin
      s_axi_awready <= 1'b0;
      s_axi_wready  <= 1'b0;
      p <= {{p[{len(st) - 1}:0], 1'b0}};
      if (busy || (|p)) cnt <= cnt + 32'd1;
      if (start_pend && ap_ready) start_pend <= 1'b0;
{cap}
      if (busy && (&got)) begin   // butun puanlar geldi: argmax boru hatti baslar
        busy <= 1'b0; got <= {A}'d0; p[0] <= 1'b1;
      end
      if (p[{len(st)}]) outreg <= {{1'b1, 27'd0, {best}}};

      if (!aw_hold && s_axi_awvalid && !s_axi_awready && !s_axi_bvalid) begin
        s_axi_awready <= 1'b1; aw_hold <= 1'b1; awaddr_q <= s_axi_awaddr;
      end
      if (!w_hold && s_axi_wvalid && !s_axi_wready && !s_axi_bvalid) begin
        s_axi_wready <= 1'b1; w_hold <= 1'b1; wdata_q <= s_axi_wdata; wstrb_q <= s_axi_wstrb;
      end
      if (aw_hold && w_hold && !s_axi_bvalid) begin
        idx = awaddr_q[5:2];
        if (idx < W) begin
          word = (idx == 0) ? inw0 : inw1;
          for (b = 0; b < 4; b = b + 1)
            if (wstrb_q[b]) word[8*b +: 8] = wdata_q[8*b +: 8];
          if (idx == 0) inw0 <= word; else inw1 <= word;
          outreg[31] <= 1'b0;                 // yeni giris gecerliyi siler
          if (idx == W - 1) begin             // son kelime hesabi baslatir
            start_pend <= 1'b1; busy <= 1'b1; got <= {A}'d0; cnt <= 32'd0; p <= 0;
          end
        end
        s_axi_bvalid <= 1'b1; aw_hold <= 1'b0; w_hold <= 1'b0;
      end
      if (s_axi_bvalid && s_axi_bready) s_axi_bvalid <= 1'b0;
    end
  end

  // okuma kanali
  always @(posedge s_axi_aclk) begin
    if (!s_axi_aresetn) begin
      s_axi_arready <= 1'b0; s_axi_rvalid <= 1'b0; s_axi_rdata <= 32'd0;
    end else begin
      s_axi_arready <= 1'b0;
      if (s_axi_arvalid && !s_axi_arready && !s_axi_rvalid) begin
        s_axi_arready <= 1'b1;
        case (s_axi_araddr[5:2])
          4'd0: s_axi_rdata <= inw0;
          4'd1: s_axi_rdata <= inw1;
          4'd4: s_axi_rdata <= outreg;
          4'd5: s_axi_rdata <= cnt;""")
    L.append("\n".join(f"          4'd{6 + j}: s_axi_rdata <= s{j};" for j in range(A)))
    L.append("""          default: s_axi_rdata <= 32'd0;
        endcase
        s_axi_rvalid <= 1'b1;
      end else if (s_axi_rvalid && s_axi_rready) begin
        s_axi_rvalid <= 1'b0;
      end
    end
  end
endmodule
""")
    return "\n".join(L)


def mock(it, mod, lat):
    """Bulut benzetimi icin sahte cekirdek: forward_int'in Verilog hali, lat cevrim gecikme, ap_ready = ap_start."""
    A, D, out = it["A"], it["D"], it["out"]
    calc, src, dst = [], "h0", "h1"
    for p in it["P"]:
        Wm, B = p["W"], p["B"]
        for o in range(Wm.shape[0]):
            terms = " + ".join(f"({int(Wm[o, k])}) * {src}[{k}]" for k in range(Wm.shape[1]) if Wm[o, k])
            bias = int(B[o]) * (1 << p["sh_b"])
            calc.append(f"        acc = (({terms or '0'}) <<< {p['sh_acc']}) " + (f"+ 64'sd{bias};" if bias >= 0 else f"- 64'sd{-bias};"))
            if p["relu"]:
                s = p["F"] - p["Fo"]
                calc += ["        if (acc < 0) acc = 0;",
                         f"        acc = (acc + {1 << (s - 1)}) >>> {s};" if s > 0 else f"        acc = acc <<< {-s};",
                         f"        if (acc > {p['amax']}) acc = {p['amax']};", f"        {dst}[{o}] = acc;"]
            else:
                calc.append(f"        r[0][{o}] <= acc <<< {16 - it['F']};")
        src, dst = dst, src
    maxw = max(max(p["W"].shape) for p in it["P"])
    mports = "".join(f",\n  output wire [31:0] {out}_{j}, output wire {out}_{j}_ap_vld" for j in range(A))
    massign = "\n".join(f"  assign {out}_{j} = r[{lat}][{j}][31:0];\n  assign {out}_{j}_ap_vld = v[{lat}];" for j in range(A))
    calc_s = "\n".join(calc)
    return f"""// Otomatik uretildi: gen/gen_pbk.py. YALNIZCA bulut benzetimi icin: {mod} ile ayni portlu davranissal sahte cekirdek
// (tamsayi basvurusu gen_klasik_c.forward_int ile ayni hesap, {lat} cevrim gecikme, ap_ready = ap_start). Karta gitmez.
module {mod} (
  input wire ap_clk, input wire ap_rst, input wire ap_start,
  output wire ap_done, output wire ap_idle, output wire ap_ready,
  input wire [{8 * D - 1}:0] input_1, input wire input_1_ap_vld{mports}
);
  assign ap_idle = 1'b1;
  assign ap_ready = ap_start;
  reg [{lat}:0] v = 0;
  reg signed [63:0] r [0:{lat}][0:{A - 1}];
  integer i, j;
  reg signed [63:0] h0 [0:{maxw - 1}];
  reg signed [63:0] h1 [0:{maxw - 1}];
  reg signed [63:0] acc;
  always @(posedge ap_clk) begin
    if (ap_rst) v <= 0;
    else begin
      v <= {{v[{lat}-1:0], ap_start & input_1_ap_vld}};
      for (i = {lat}; i > 0; i = i - 1)
        for (j = 0; j < {A}; j = j + 1) r[i][j] <= r[i-1][j];
      if (ap_start & input_1_ap_vld) begin
        for (j = 0; j < {D}; j = j + 1) h0[j] = $signed(input_1[8*j +: 8]);
{calc_s}
      end
    end
  end
  assign ap_done = v[{lat}];
{massign}
endmodule
"""


def testbench(it, tag, words, raw, act):
    A, W, N = it["A"], it["W"], len(act)
    init = []
    for v in range(N):
        init += [f"    gin[{v * W + k}] = 32'h{int(words[v, k]):08x};" for k in range(W)]
        init += [f"    gs[{v * A + k}] = 32'h{int(raw[v, k]) & 0xFFFFFFFF:08x};" for k in range(A)]
        init.append(f"    ga[{v}] = 4'd{int(act[v])};")
    init_s = "\n".join(init)
    return f"""// Otomatik uretildi: gen/gen_pbk.py. axi_pbk_{tag} icin altin vektor testbench'i ({N} vektor, gomulu).
// Her vektor: W kelime yaz (AW/W sirasi degisir), 0x10'u gecerli olana kadar oku, eylem + {A} puan + sayac.
`timescale 1ns/1ps
module tb_pbk_{tag};
  reg clk = 0, rstn = 0;
  always #5 clk = ~clk;
  reg [5:0] awaddr = 0, araddr = 0; reg awvalid = 0, wvalid = 0, bready = 0, arvalid = 0, rready = 0;
  reg [31:0] wdata = 0; reg [3:0] wstrb = 4'hF;
  wire awready, wready, bvalid, arready, rvalid; wire [1:0] bresp, rresp; wire [31:0] rdata;
  axi_pbk_{tag} dut (.s_axi_aclk(clk), .s_axi_aresetn(rstn), .s_axi_awaddr(awaddr), .s_axi_awprot(3'b0),
    .s_axi_awvalid(awvalid), .s_axi_awready(awready), .s_axi_wdata(wdata), .s_axi_wstrb(wstrb), .s_axi_wvalid(wvalid),
    .s_axi_wready(wready), .s_axi_bresp(bresp), .s_axi_bvalid(bvalid), .s_axi_bready(bready), .s_axi_araddr(araddr),
    .s_axi_arprot(3'b0), .s_axi_arvalid(arvalid), .s_axi_arready(arready), .s_axi_rdata(rdata), .s_axi_rresp(rresp),
    .s_axi_rvalid(rvalid), .s_axi_rready(rready));
  reg [31:0] gin [0:{N * W - 1}];
  reg [31:0] gs [0:{N * A - 1}];
  reg [3:0] ga [0:{N - 1}];
  integer t; reg awd, wd;
  task axi_write(input [5:0] a, input [31:0] d, input integer mode);
    begin
      awd = 0; wd = 0; t = 0; bready <= 1;
      while (!(awd && wd)) begin
        @(posedge clk);
        if (awvalid && awready) begin awvalid <= 0; awd = 1; end
        if (wvalid && wready) begin wvalid <= 0; wd = 1; end
        if (!awd && !awvalid && t == (mode == 2 ? 2 : 0)) begin awaddr <= a; awvalid <= 1; end
        if (!wd && !wvalid && t == (mode == 1 ? 1 : 0)) begin wdata <= d; wvalid <= 1; end
        t = t + 1;
      end
      while (!bvalid) @(posedge clk);
      @(posedge clk); bready <= 0;
    end
  endtask
  task axi_read(input [5:0] a, output [31:0] d);
    begin
      @(posedge clk); araddr <= a; arvalid <= 1; rready <= 1;
      @(posedge clk); while (!arready) @(posedge clk);
      arvalid <= 0;
      while (!rvalid) @(posedge clk);
      d = rdata; @(posedge clk); rready <= 0;
    end
  endtask
  integer i, k, n, err, polls, maxpoll, cmin, cmax;
  reg [31:0] r;
  initial begin
{init_s}
    err = 0; maxpoll = 0; cmin = 100000; cmax = 0;
    repeat (5) @(posedge clk); rstn = 1; repeat (3) @(posedge clk);
    for (i = 0; i < {N}; i = i + 1) begin
      for (k = 0; k < {W}; k = k + 1) axi_write(4 * k, gin[i * {W} + k], (i + k) % 3);
      polls = 0; r = 0;
      while (!r[31] && polls < 200) begin axi_read(6'h10, r); polls = polls + 1; end
      if (polls > maxpoll) maxpoll = polls;
      n = (r[31] && r[3:0] == ga[i]) ? 0 : 1;
      for (k = 0; k < {A}; k = k + 1) begin axi_read(6'h18 + 4 * k, r); if (r !== gs[i * {A} + k]) n = 1; end
      axi_read(6'h14, r); if (r < cmin) cmin = r; if (r > cmax) cmax = r;
      if (n && err < 5) $display("HATA vektor %0d", i);
      err = err + n;
    end
    $display("TB_SONUC axi_pbk_{tag}: %0d vektor, %0d hata, en cok %0d okuma, sayac %0d-%0d -> %s",
             {N}, err, maxpoll, cmin, cmax, err ? "KALDI" : "GECTI");
    $finish;
  end
endmodule
"""


def cf(v):
    return repr(float(v)) + "f"


def tablo(it, tag, X, words, raw, act, lo, hi):
    d, D, A, W, N = it["d"], it["D"], it["A"], it["W"], len(act)
    k = it["k"]
    return f"""/* Otomatik uretildi: gen/gen_pbk.py. Elle degistirmeyin. {NET} -> FPGA cekirdegi hk_{tag} @0x{BASE:08X}. */
#ifndef PBK_TABLE_H
#define PBK_TABLE_H
#include <stdint.h>
#include "k{k}_klasik.h"
#include "k{k}_neon.h"
#define PBK_TAG "{tag}"
#define PBK_AG "{NET}"
#define PBK_BASE 0x{BASE:08X}u
#define PBK_D {D}
#define PBK_A {A}
#define PBK_W {W}
#define PBK_GOLD {N}
#define PBK_ARM k{k}_policy_from_obs
#define PBK_NEON k{k}_policy_neon
static const float pbk_mu[{D}] = {{{", ".join(cf(v) for v in np.float32(d["input"]["mu"]))}}};
static const float pbk_sd[{D}] = {{{", ".join(cf(v) for v in np.float32(d["input"]["std"]))}}};
static inline void pbk_pack(const float *x, uint32_t *w)
{{
    uint32_t a[2] = {{0u, 0u}};
    for (int j = 0; j < {D}; j++) {{
        float t = (x[j] - pbk_mu[j]) / pbk_sd[j] * 32.0f + 0.5f;
        if (t < -128.0f) t = -128.0f; else if (t > 127.0f) t = 127.0f;   /* klasik C ile ayni */
        int32_t q = (int32_t)t; if ((float)q > t) q--;
        a[j >> 2] |= ((uint32_t)q & 0xFFu) << (8 * (j & 3));
    }}
    w[0] = a[0]; w[1] = a[1];
}}
static const float pbk_gx[{N}][{D}] = {{{", ".join("{" + ", ".join(cf(v) for v in x) + "}" for x in X)}}};
static const uint32_t pbk_gw[{N}][{W}] = {{{", ".join("{" + ", ".join(f"0x{int(v):08x}u" for v in w) + "}" for w in words)}}};
static const int32_t pbk_gs[{N}][{A}] = {{{", ".join("{" + ", ".join(str(int(v)) for v in s) + "}" for s in raw)}}};
static const uint8_t pbk_ga[{N}] = {{{", ".join(str(int(v)) for v in act)}}};
static const float pbk_lo[{D}] = {{{", ".join(cf(v) for v in lo)}}};
static const float pbk_hi[{D}] = {{{", ".join(cf(v) for v in hi)}}};
#endif
"""


def main():
    global NET
    ap = argparse.ArgumentParser()
    ap.add_argument("--tag", required=True, help="kisa ad, ornek pb_64_r12r16 (gen/hls4ml_cevir.kisa_ad)")
    ap.add_argument("--lat", type=int, default=30, help="sahte cekirdegin gecikmesi (yalnizca bulut benzetimi)")
    ap.add_argument("--net", default=NET)
    ap.add_argument("--kart", default=None, help="kart paketi klasoru (varsayilan: gen_pb_kart AGLAR sirasi, gen/out/pb)")
    ap.add_argument("--out", default="gen/out/pbk")
    a = ap.parse_args()
    NET = a.net
    for p in ["hw/ip/pbk", "hw/tb", a.out]:
        os.makedirs(p, exist_ok=True)
    it = info(a.kart)
    mod = f"hk_{a.tag}"
    X, words, raw, act, lo, hi = golden(it)
    open(f"hw/ip/pbk/axi_pbk_{a.tag}.v", "w").write(wrapper(it, a.tag, mod))
    open(f"hw/tb/mock_{mod}.v", "w").write(mock(it, mod, a.lat))
    open(f"hw/tb/tb_pbk_{a.tag}.v", "w").write(testbench(it, a.tag, words, raw, act))
    open(f"{a.out}/pbk_table.h", "w").write(tablo(it, a.tag, X, words, raw, act, lo, hi))
    print(f"{a.tag}: {mod} D={it['D']} A={it['A']} W={it['W']} F={it['F']} k{it['k']} @0x{BASE:08X}, {len(act)} altin vektor, "
          f"eylem dagilimi {np.bincount(act, minlength=it['A']).tolist()}")


if __name__ == "__main__":
    main()
