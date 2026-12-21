"""H3 2. adim, kart: hls4ml cekirdekleri (gen/hls4ml_cevir.py --proje auto, ust modul hk_<etiket>) icin AXI-Lite kabugu,
testbench, bulut icin davranissal sahte cekirdek ve kart programi tablosu.
Kayit haritasi (sozlesme madde 7 ile ayni el sikisma; puanlar 32 bit oldugu icin 0x18-0x24):
  0x00, 0x04  giris kelimeleri: nicemli girisler q_i (ap_fixed<8,3>, int8), kelime k'nin bayt j'si = q_(4k+j)
              (CartPole D=4 -> W=1, Acrobot D=6 ve LunarLander D=8 -> W=2); son kelimenin yazilmasi hesabi baslatir
  0x10        cikis: bit 31 gecerli, bit 1:0 eylem (argmax, esitlikte en kucuk indeks, isaretli karsilastirma)
  0x14        PL cevrim sayaci (son kelimeden gecerliye kadar)
  0x18-0x24   puan 0..3: cekirdegin ham ap_fixed<32,16> cikisi (gercek deger * 2^16)
Altin vektorler: esik araligindan rastgele gozlem (+ uc durumlar), q ve puanlar gen_klasik_c.forward_int ile
(hls4ml C benzetimiyle 10000 gozlemde birebir). Ham puan = h << (16 - F).
Kullanim: python gen/gen_hk.py  -> hw/ip/hk/, hw/tb/, gen/out/hk/"""
import json, os, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_klasik_c as gk
import hls4ml_cevir as hc

IPS = ["cartpole_K-lin_b4_s0", "acrobot_K-lin_b4_s0", "lunarlander_K-lin_b4_s0", "lunarlander_K-32_b8_s0"]
BASE = [0x43C00000, 0x43C10000, 0x43C20000, 0x43C30000]
ARM_EK = ["cartpole_K-lin_b0_s0", "acrobot_K-lin_b0_s0", "lunarlander_K-lin_b0_s0"]   # yalnizca ARM'da surelenir
NEON = {"lunarlander_K-lin_b0_s0", "lunarlander_K-32_b8_s0"}   # NEON hali de surelenir (gen/out/neon)
N_GOLD = 200


def info(n):
    d = json.load(open(f"data/klasik/{n}.json"))
    P = gk.plan(d)
    D, A = len(d["input"]["mu"]), d["layers"][-1]["n_out"]
    F = P[-1]["F"]
    assert F <= 16 and 2 <= A <= 4 and D <= 8
    return dict(n=n, d=d, P=P, D=D, A=A, W=(8 * D + 31) // 32, F=F, tag=hc.kisa_ad(n), mod=hc.proje_adi(n, "auto"),
                out=f"layer{2 * len(d['layers'])}_out", k=gk.NETS.index(n))


def golden(it, rng):
    d, D = it["d"], it["D"]
    T = np.asarray(json.load(open(f"data/thresholds_{gk.NAMES[d['task']]}_k16.json"))["thresholds"], np.float32)
    lo, hi = T[:, 0], T[:, -1]
    X = (lo - 0.1 * (hi - lo) + 1.2 * (hi - lo) * rng.random((N_GOLD, D))).astype(np.float32)
    mu, sd = np.float32(d["input"]["mu"]), np.float32(d["input"]["std"])
    X[0] = mu + sd * np.float32(10)       # doyma: q = 127
    X[1] = mu - sd * np.float32(10)       # doyma: q = -128
    X[2] = mu                             # q = 0
    q = gk.quant_input(d, X)
    h = gk.forward_int(it["P"], q)
    raw = h * (1 << (16 - it["F"]))
    assert np.all(np.abs(raw) < 2 ** 31)
    act = np.argmax(h, 1)
    words = np.zeros((N_GOLD, it["W"]), np.uint64)
    for j in range(D):
        words[:, j // 4] |= (q[:, j].astype(np.int64) & 0xFF).astype(np.uint64) << np.uint64(8 * (j % 4))
    return X, q, words.astype(np.uint32), raw.astype(np.int64), act


WRAP = """// Otomatik uretildi: gen/gen_hk.py. Elle degistirmeyin.
// AXI-Lite kabugu: {n} (D={D}, {A} eylem, W={W}) cekirdegi {mod} (hls4ml, Vitis HLS 2024.1, II=1).
// Kayit haritasi gen/gen_hk.py basinda. Son giris kelimesi -> ap_start (ap_ready gorulene kadar) -> her cikisin ap_vld'si
// yakalanir -> hepsi gelince argmax -> 0x10 gecerli.
`timescale 1ns/1ps
module axi_hk_{tag} (
  (* X_INTERFACE_INFO = "xilinx.com:signal:clock:1.0 s_axi_aclk CLK" *)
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
  input  wire        s_axi_rready
);
  localparam W = {W};
  localparam A = {A};
  assign s_axi_bresp = 2'b00;
  assign s_axi_rresp = 2'b00;

  reg [31:0] inw0 = 32'd0, inw1 = 32'd0;
  reg [31:0] outreg = 32'd0, cnt = 32'd0;
  reg signed [31:0] s0 = 0, s1 = 0, s2 = 0, s3 = 0;
  reg [3:0] got = 4'd0;
  reg start_pend = 1'b0, busy = 1'b0, fin = 1'b0;
  reg aw_hold = 1'b0, w_hold = 1'b0;
  reg [5:0] awaddr_q = 6'd0;
  reg [31:0] wdata_q = 32'd0;
  reg [3:0] wstrb_q = 4'd0;

  // cekirdek
  wire ap_done, ap_idle, ap_ready;
{core_wires}
  wire [63:0] inbits = {{inw1, inw0}};
  {mod} core (
    .ap_clk(s_axi_aclk), .ap_rst(~s_axi_aresetn), .ap_start(start_pend),
    .ap_done(ap_done), .ap_idle(ap_idle), .ap_ready(ap_ready),
    .input_1(inbits[{inmsb}:0]), .input_1_ap_vld(start_pend){core_ports}
  );
  wire [3:0] need = (A == 2) ? 4'b0011 : (A == 3) ? 4'b0111 : 4'b1111;

  // argmax (isaretli, esitlikte en kucuk indeks)
  wire [1:0] b01 = (s1 > s0) ? 2'd1 : 2'd0;
  wire signed [31:0] m01 = (s1 > s0) ? s1 : s0;
  wire [1:0] b012 = (A >= 3 && s2 > m01) ? 2'd2 : b01;
  wire signed [31:0] m012 = (A >= 3 && s2 > m01) ? s2 : m01;
  wire [1:0] best = (A >= 4 && s3 > m012) ? 2'd3 : b012;

  integer b;
  reg [31:0] word;
  reg [3:0] idx;
  always @(posedge s_axi_aclk) begin
    if (!s_axi_aresetn) begin
      s_axi_awready <= 1'b0; s_axi_wready <= 1'b0; s_axi_bvalid <= 1'b0;
      aw_hold <= 1'b0; w_hold <= 1'b0;
      inw0 <= 32'd0; inw1 <= 32'd0; outreg <= 32'd0; cnt <= 32'd0;
      got <= 4'd0; start_pend <= 1'b0; busy <= 1'b0; fin <= 1'b0;
    end else begin
      s_axi_awready <= 1'b0;
      s_axi_wready  <= 1'b0;
      fin <= 1'b0;
      if (busy) cnt <= cnt + 32'd1;
      if (start_pend && ap_ready) start_pend <= 1'b0;
{capture}
      if (busy && ((got & need) == need)) begin   // butun puanlar geldi: bir sonraki cevrimde argmax yazilir
        busy <= 1'b0; got <= 4'd0; fin <= 1'b1;
      end
      if (fin) outreg <= {{1'b1, 29'd0, best}};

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
            start_pend <= 1'b1; busy <= 1'b1; got <= 4'd0; cnt <= 32'd0; fin <= 1'b0;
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
          4'd1: s_axi_rdata <= (W > 1) ? inw1 : 32'd0;
          4'd4: s_axi_rdata <= outreg;
          4'd5: s_axi_rdata <= cnt;
          4'd6: s_axi_rdata <= s0;
          4'd7: s_axi_rdata <= s1;
          4'd8: s_axi_rdata <= s2;
          4'd9: s_axi_rdata <= s3;
          default: s_axi_rdata <= 32'd0;
        endcase
        s_axi_rvalid <= 1'b1;
      end else if (s_axi_rvalid && s_axi_rready) begin
        s_axi_rvalid <= 1'b0;
      end
    end
  end
endmodule
"""

MOCK = """// Otomatik uretildi: gen/gen_hk.py. YALNIZCA bulut benzetimi icin: {mod} ile ayni portlu davranissal sahte cekirdek
// (tamsayi basvurusu gen_klasik_c.forward_int ile ayni hesap, {lat} cevrim gecikme, ap_ready = ap_start). Karta gitmez.
module {mod} (
  input wire ap_clk, input wire ap_rst, input wire ap_start,
  output wire ap_done, output wire ap_idle, output wire ap_ready,
  input wire [{inmsb}:0] input_1, input wire input_1_ap_vld{mports}
);
  assign ap_idle = 1'b1;
  assign ap_ready = ap_start;
  reg [{lat}:0] v = 0;
  reg signed [63:0] r [0:{lat}][0:{am1}];
  integer i, j;
  reg signed [63:0] h0 [0:{maxw}];
  reg signed [63:0] h1 [0:{maxw}];
  reg signed [63:0] acc;
  always @(posedge ap_clk) begin
    if (ap_rst) v <= 0;
    else begin
      v <= {{v[{lat}-1:0], ap_start & input_1_ap_vld}};
      for (i = {lat}; i > 0; i = i - 1)
        for (j = 0; j < {A}; j = j + 1) r[i][j] <= r[i-1][j];
      if (ap_start & input_1_ap_vld) begin
        for (j = 0; j < {D}; j = j + 1) h0[j] = $signed(input_1[8*j +: 8]);
{calc}
      end
    end
  end
  assign ap_done = v[{lat}];
{massign}
endmodule
"""

TB = """// Otomatik uretildi: gen/gen_hk.py. axi_hk_{tag} icin altin vektor testbench'i ({N} vektor, gomulu).
// Her vektor: W kelime yaz (AW/W sirasi degisir), 0x10'u gecerli olana kadar oku, eylem + {A} puan + sayac.
`timescale 1ns/1ps
module tb_hk_{tag};
  reg clk = 0, rstn = 0;
  always #5 clk = ~clk;
  reg [5:0] awaddr = 0, araddr = 0; reg awvalid = 0, wvalid = 0, bready = 0, arvalid = 0, rready = 0;
  reg [31:0] wdata = 0; reg [3:0] wstrb = 4'hF;
  wire awready, wready, bvalid, arready, rvalid; wire [1:0] bresp, rresp; wire [31:0] rdata;
  axi_hk_{tag} dut (.s_axi_aclk(clk), .s_axi_aresetn(rstn), .s_axi_awaddr(awaddr), .s_axi_awprot(3'b0),
    .s_axi_awvalid(awvalid), .s_axi_awready(awready), .s_axi_wdata(wdata), .s_axi_wstrb(wstrb), .s_axi_wvalid(wvalid),
    .s_axi_wready(wready), .s_axi_bresp(bresp), .s_axi_bvalid(bvalid), .s_axi_bready(bready), .s_axi_araddr(araddr),
    .s_axi_arprot(3'b0), .s_axi_arvalid(arvalid), .s_axi_arready(arready), .s_axi_rdata(rdata), .s_axi_rresp(rresp),
    .s_axi_rvalid(rvalid), .s_axi_rready(rready));
  reg [31:0] gin [0:{NW}];
  reg [31:0] gs [0:{NA}];
  reg [1:0] ga [0:{N1}];
  // mode 0: AW ve W birlikte; 1: W bir cevrim sonra; 2: AW iki cevrim sonra (ready her cevrimde izlenir)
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
{init}
    err = 0; maxpoll = 0; cmin = 1000; cmax = 0;
    repeat (5) @(posedge clk); rstn = 1; repeat (3) @(posedge clk);
    for (i = 0; i < {N}; i = i + 1) begin
      for (k = 0; k < {W}; k = k + 1) axi_write(4 * k, gin[i * {W} + k], (i + k) % 3);
      polls = 0; r = 0;
      while (!r[31] && polls < 100) begin axi_read(6'h10, r); polls = polls + 1; end
      if (polls > maxpoll) maxpoll = polls;
      n = (r[31] && r[1:0] == ga[i]) ? 0 : 1;
      for (k = 0; k < {A}; k = k + 1) begin axi_read(6'h18 + 4 * k, r); if (r !== gs[i * {A} + k]) n = 1; end
      axi_read(6'h14, r); if (r < cmin) cmin = r; if (r > cmax) cmax = r;
      if (n && err < 5) $display("HATA vektor %0d", i);
      err = err + n;
    end
    $display("TB_SONUC axi_hk_{tag}: %0d vektor, %0d hata, en cok %0d okuma, sayac %0d-%0d -> %s",
             {N}, err, maxpoll, cmin, cmax, err ? "KALDI" : "GECTI");
    $finish;
  end
endmodule
"""


def mock_calc(it):
    """Davranissal sahte cekirdek icin forward_int'in Verilog hali (h0 -> h1 -> h0 ...)."""
    lines, src, dst = [], "h0", "h1"
    for li, p in enumerate(it["P"]):
        W, B = p["W"], p["B"]
        for o in range(W.shape[0]):
            terms = " + ".join(f"({int(W[o, k])}) * {src}[{k}]" for k in range(W.shape[1]) if W[o, k])
            bias = int(B[o]) * (1 << p["sh_b"])
            lines.append(f"        acc = (({terms or '0'}) <<< {p['sh_acc']}) " + (f"+ 64'sd{bias};" if bias >= 0 else f"- 64'sd{-bias};"))
            if p["relu"]:
                s = p["F"] - p["Fo"]
                lines.append("        if (acc < 0) acc = 0;")
                lines.append(f"        acc = (acc + {1 << (s - 1)}) >>> {s};" if s > 0 else f"        acc = acc <<< {-s};")
                lines.append(f"        if (acc > {p['amax']}) acc = {p['amax']};")
                lines.append(f"        {dst}[{o}] = acc;")
            else:
                lines.append(f"        r[0][{o}] <= acc <<< {16 - it['F']};")
        src, dst = dst, src
    return "\n".join(lines)


def c_float(v):
    return repr(float(v)) + "f"


def main():
    for p in ["hw/ip/hk", "hw/tb", "gen/out/hk"]:
        os.makedirs(p, exist_ok=True)
    rng = np.random.default_rng(7)
    its = [info(n) for n in IPS]
    rows, gold_c = [], []
    for i, it in enumerate(its):
        tag, mod, A, W, D, out = it["tag"], it["mod"], it["A"], it["W"], it["D"], it["out"]
        inmsb = 8 * D - 1
        core_wires = "\n".join(f"  wire [31:0] o{j}; wire o{j}_vld;" for j in range(A))
        core_ports = "".join(f",\n    .{out}_{j}(o{j}), .{out}_{j}_ap_vld(o{j}_vld)" for j in range(A))
        capture = "\n".join(f"      if (busy && o{j}_vld) begin s{j} <= o{j}; got[{j}] <= 1'b1; end" for j in range(A))
        open(f"hw/ip/hk/axi_hk_{tag}.v", "w").write(WRAP.format(
            n=it["n"], D=D, A=A, W=W, mod=mod, tag=tag, inmsb=inmsb, core_wires=core_wires, core_ports=core_ports,
            capture=capture))
        lat = 3 + i   # sahte gecikme ag basina farkli
        maxw = max(max(p["W"].shape) for p in it["P"])
        open(f"hw/tb/mock_{mod}.v", "w").write(MOCK.format(
            mod=mod, lat=lat, inmsb=inmsb, A=A, am1=A - 1, D=D, maxw=maxw - 1, calc=mock_calc(it),
            mports="".join(f",\n  output wire [31:0] {out}_{j}, output wire {out}_{j}_ap_vld" for j in range(A)),
            massign="\n".join(f"  assign {out}_{j} = r[{lat}][{j}][31:0];\n  assign {out}_{j}_ap_vld = v[{lat}];"
                              for j in range(A))))
        X, q, words, raw, act = golden(it, rng)
        init = []
        for v in range(N_GOLD):
            for k in range(W):
                init.append(f"    gin[{v * W + k}] = 32'h{int(words[v, k]):08x};")
            for k in range(A):
                init.append(f"    gs[{v * A + k}] = 32'h{int(raw[v, k]) & 0xFFFFFFFF:08x};")
            init.append(f"    ga[{v}] = 2'd{int(act[v])};")
        open(f"hw/tb/tb_hk_{tag}.v", "w").write(TB.format(
            tag=tag, N=N_GOLD, A=A, W=W, NW=N_GOLD * W - 1, NA=N_GOLD * A - 1, N1=N_GOLD - 1, init="\n".join(init)))
        # kart: paketleme fonksiyonu (klasik C ile ayni nicemleme) ve altin veriler
        d = it["d"]
        mu = ", ".join(c_float(v) for v in np.float32(d["input"]["mu"]))
        sd = ", ".join(c_float(v) for v in np.float32(d["input"]["std"]))
        gold_c.append(f"""static const float hk{i}_mu[{D}] = {{{mu}}};
static const float hk{i}_sd[{D}] = {{{sd}}};
static void hk{i}_pack(const float *x, uint32_t *w)
{{
    uint32_t a[2] = {{0u, 0u}};
    for (int j = 0; j < {D}; j++) {{
        float t = (x[j] - hk{i}_mu[j]) / hk{i}_sd[j] * 32.0f + 0.5f;
        if (t < -128.0f) t = -128.0f; else if (t > 127.0f) t = 127.0f;   /* klasik C ile ayni */
        int32_t q = (int32_t)t; if ((float)q > t) q--;
        a[j >> 2] |= ((uint32_t)q & 0xFFu) << (8 * (j & 3));
    }}
    for (int k = 0; k < {W}; k++) w[k] = a[k];
}}
static const float hk{i}_gx[{N_GOLD}][8] = {{{", ".join("{" + ", ".join(c_float(v) for v in x) + "}" for x in X)}}};
static const uint32_t hk{i}_gw[{N_GOLD}][2] = {{{", ".join("{" + ", ".join(f"0x{int(v):08x}u" for v in list(w) + [0] * (2 - W)) + "}" for w in words)}}};
static const int32_t hk{i}_gs[{N_GOLD}][4] = {{{", ".join("{" + ", ".join(str(int(v)) for v in list(s) + [0] * (4 - A)) + "}" for s in raw)}}};
static const uint8_t hk{i}_ga[{N_GOLD}] = {{{", ".join(str(int(v)) for v in act)}}};
""")
        T = np.asarray(json.load(open(f"data/thresholds_{gk.NAMES[d['task']]}_k16.json"))["thresholds"], np.float32)
        lo = ", ".join(c_float(v) for v in T[:, 0]); hi = ", ".join(c_float(v) for v in T[:, -1])
        gold_c.append(f"static const float hk{i}_lo[{D}] = {{{lo}}};\nstatic const float hk{i}_hi[{D}] = {{{hi}}};\n")
        macs = sum(L["n_in"] * L["n_out"] for L in d["layers"])
        neon = f"k{it['k']}_policy_neon" if it["n"] in NEON else "0"
        rows.append(f'    {{"{d["task"]}", "{tag}", "{it["n"]}", 0x{BASE[i]:08X}u, {D}, {A}, {W}, {d["bits"]}, {macs}, '
                    f'hk{i}_pack, k{it["k"]}_policy_from_obs, {neon}, hk{i}_gx, hk{i}_gw, hk{i}_gs, hk{i}_ga, hk{i}_lo, hk{i}_hi}},')
        print(f"{tag}: {mod} D={D} A={A} W={W} F={it['F']} k{it['k']} @0x{BASE[i]:08X}, eylem dagilimi "
              f"{np.bincount(act, minlength=A).tolist()}")
    ek = []
    for n in ARM_EK:
        d = json.load(open(f"data/klasik/{n}.json")); k = gk.NETS.index(n)
        neon = f"k{k}_policy_neon" if n in NEON else "0"
        macs = sum(L["n_in"] * L["n_out"] for L in d["layers"])
        ek.append(f'    {{"{d["task"]}", "{n}", {len(d["input"]["mu"])}, {macs}, k{k}_policy_from_obs, {neon}}},')
    kk = sorted({it["k"] for it in its} | {gk.NETS.index(n) for n in ARM_EK})
    nk = sorted({gk.NETS.index(n) for n in NEON})
    h = ["/* Otomatik uretildi: gen/gen_hk.py. Elle degistirmeyin. */", "#ifndef HK_TABLE_H", "#define HK_TABLE_H",
         "#include <stdint.h>", *[f'#include "k{k}_klasik.h"' for k in kk], *[f'#include "k{k}_neon.h"' for k in nk],
         f"#define HK_N {len(its)}", f"#define HK_GOLD {N_GOLD}", f"#define HK_EK {len(ek)}",
         "typedef struct {", "    const char *task, *tag, *net;", "    uint32_t base;", "    int D, A, W, bits, macs;",
         "    void (*pack)(const float *, uint32_t *);", "    int (*policy_from_obs)(const float *);",
         "    int (*policy_neon)(const float *);   /* 0 = yok */",
         "    const float (*gx)[8];", "    const uint32_t (*gw)[2];", "    const int32_t (*gs)[4];", "    const uint8_t *ga;",
         "    const float *lo, *hi;", "} hk_ip_t;",
         "typedef struct { const char *task, *net; int D, macs; int (*policy_from_obs)(const float *); "
         "int (*policy_neon)(const float *); } hk_arm_t;",
         *gold_c, "static const hk_ip_t hk_ips[HK_N] = {", *rows, "};",
         "static const hk_arm_t hk_arm[HK_EK] = {", *ek, "};", "#endif"]
    open("gen/out/hk/hk_table.h", "w").write("\n".join(h) + "\n")
    print("gen/out/hk/hk_table.h, hw/ip/hk/axi_hk_*.v, hw/tb/tb_hk_*.v, hw/tb/mock_hk_*.v yazildi; klasik C:", kk,
          "NEON:", nk)


if __name__ == "__main__":
    main()
