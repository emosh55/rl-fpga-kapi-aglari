// Otomatik uretildi: gen/gen_pbk.py. Elle degistirmeyin.
// AXI-Lite kabugu: swingup_K-16_b8_s0 (D=5, 2 eylem, W=2) cekirdegi hk_su_16_v (elle yazilmis, gen/gen_mlp_v.py).
// Kayit haritasi gen/gen_pbk.py basinda. Son giris kelimesi -> ap_start (ap_ready gorulene kadar) -> her cikisin ap_vld'si
// yakalanir -> hepsi gelince 1 asamali argmax -> 0x10 gecerli.
`timescale 1ns/1ps
module axi_pbk_su_16_v (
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
  localparam W = 2;
  localparam A = 2;
  assign s_axi_bresp = 2'b00;
  assign s_axi_rresp = 2'b00;

  reg [31:0] inw0 = 32'd0, inw1 = 32'd0;
  reg [31:0] outreg = 32'd0, cnt = 32'd0;
  reg [1:0] got = 2'd0;
  reg start_pend = 1'b0, busy = 1'b0;
  reg aw_hold = 1'b0, w_hold = 1'b0;
  reg [5:0] awaddr_q = 6'd0;
  reg [31:0] wdata_q = 32'd0;
  reg [3:0] wstrb_q = 4'd0;
  reg [1:0] p = 0;   // argmax boru hatti gecerli bitleri (p[0]: puanlar hazir)
  reg signed [31:0] s0 = 0;
  reg signed [31:0] s1 = 0;
  reg signed [31:0] v1_0 = 0; reg [3:0] i1_0 = 4'd0;

  // cekirdek
  wire ap_done, ap_idle, ap_ready;
  wire [31:0] o0; wire o0_vld;
  wire [31:0] o1; wire o1_vld;
  wire [63:0] inbits = {inw1, inw0};
  hk_su_16_v core (
    .ap_clk(s_axi_aclk), .ap_rst(~s_axi_aresetn), .ap_start(start_pend),
    .ap_done(ap_done), .ap_idle(ap_idle), .ap_ready(ap_ready),
    .input_1(inbits[39:0]), .input_1_ap_vld(start_pend),
    .layer4_out_0(o0), .layer4_out_0_ap_vld(o0_vld),
    .layer4_out_1(o1), .layer4_out_1_ap_vld(o1_vld)
  );

  // argmax boru hatti (isaretli; sag yalnizca kesin buyukse secilir -> esitlikte en kucuk indeks)
  always @(posedge s_axi_aclk) begin
    v1_0 <= (s1 > s0) ? s1 : s0; i1_0 <= (s1 > s0) ? 4'd1 : 4'd0;
  end

  integer b;
  reg [31:0] word;
  reg [3:0] idx;
  always @(posedge s_axi_aclk) begin
    if (!s_axi_aresetn) begin
      s_axi_awready <= 1'b0; s_axi_wready <= 1'b0; s_axi_bvalid <= 1'b0;
      aw_hold <= 1'b0; w_hold <= 1'b0;
      inw0 <= 32'd0; inw1 <= 32'd0; outreg <= 32'd0; cnt <= 32'd0;
      got <= 2'd0; start_pend <= 1'b0; busy <= 1'b0; p <= 0;
    end else begin
      s_axi_awready <= 1'b0;
      s_axi_wready  <= 1'b0;
      p <= {p[0:0], 1'b0};
      if (busy || (|p)) cnt <= cnt + 32'd1;
      if (start_pend && ap_ready) start_pend <= 1'b0;
      if (busy && o0_vld) begin s0 <= o0; got[0] <= 1'b1; end
      if (busy && o1_vld) begin s1 <= o1; got[1] <= 1'b1; end
      if (busy && (&got)) begin   // butun puanlar geldi: argmax boru hatti baslar
        busy <= 1'b0; got <= 2'd0; p[0] <= 1'b1;
      end
      if (p[1]) outreg <= {1'b1, 27'd0, i1_0};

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
            start_pend <= 1'b1; busy <= 1'b1; got <= 2'd0; cnt <= 32'd0; p <= 0;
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
          4'd5: s_axi_rdata <= cnt;
          4'd6: s_axi_rdata <= s0;
          4'd7: s_axi_rdata <= s1;
          default: s_axi_rdata <= 32'd0;
        endcase
        s_axi_rvalid <= 1'b1;
      end else if (s_axi_rvalid && s_axi_rready) begin
        s_axi_rvalid <= 1'b0;
      end
    end
  end
endmodule
