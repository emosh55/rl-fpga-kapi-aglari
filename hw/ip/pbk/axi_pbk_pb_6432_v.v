// Otomatik uretildi: gen/gen_pbk.py. Elle degistirmeyin.
// AXI-Lite kabugu: pendubot_t6r_K-64x32_b8_m_s0 (D=6, 9 eylem, W=2) cekirdegi hk_pb_6432_v (hls4ml, Vitis HLS 2024.1).
// Kayit haritasi gen/gen_pbk.py basinda. Son giris kelimesi -> ap_start (ap_ready gorulene kadar) -> her cikisin ap_vld'si
// yakalanir -> hepsi gelince 4 asamali argmax -> 0x10 gecerli.
`timescale 1ns/1ps
module axi_pbk_pb_6432_v (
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
  localparam A = 9;
  assign s_axi_bresp = 2'b00;
  assign s_axi_rresp = 2'b00;

  reg [31:0] inw0 = 32'd0, inw1 = 32'd0;
  reg [31:0] outreg = 32'd0, cnt = 32'd0;
  reg [8:0] got = 9'd0;
  reg start_pend = 1'b0, busy = 1'b0;
  reg aw_hold = 1'b0, w_hold = 1'b0;
  reg [5:0] awaddr_q = 6'd0;
  reg [31:0] wdata_q = 32'd0;
  reg [3:0] wstrb_q = 4'd0;
  reg [4:0] p = 0;   // argmax boru hatti gecerli bitleri (p[0]: puanlar hazir)
  reg signed [31:0] s0 = 0;
  reg signed [31:0] s1 = 0;
  reg signed [31:0] s2 = 0;
  reg signed [31:0] s3 = 0;
  reg signed [31:0] s4 = 0;
  reg signed [31:0] s5 = 0;
  reg signed [31:0] s6 = 0;
  reg signed [31:0] s7 = 0;
  reg signed [31:0] s8 = 0;
  reg signed [31:0] v1_0 = 0; reg [3:0] i1_0 = 4'd0;
  reg signed [31:0] v1_1 = 0; reg [3:0] i1_1 = 4'd0;
  reg signed [31:0] v1_2 = 0; reg [3:0] i1_2 = 4'd0;
  reg signed [31:0] v1_3 = 0; reg [3:0] i1_3 = 4'd0;
  reg signed [31:0] v1_4 = 0; reg [3:0] i1_4 = 4'd0;
  reg signed [31:0] v2_0 = 0; reg [3:0] i2_0 = 4'd0;
  reg signed [31:0] v2_1 = 0; reg [3:0] i2_1 = 4'd0;
  reg signed [31:0] v2_2 = 0; reg [3:0] i2_2 = 4'd0;
  reg signed [31:0] v3_0 = 0; reg [3:0] i3_0 = 4'd0;
  reg signed [31:0] v3_1 = 0; reg [3:0] i3_1 = 4'd0;
  reg signed [31:0] v4_0 = 0; reg [3:0] i4_0 = 4'd0;

  // cekirdek
  wire ap_done, ap_idle, ap_ready;
  wire [31:0] o0; wire o0_vld;
  wire [31:0] o1; wire o1_vld;
  wire [31:0] o2; wire o2_vld;
  wire [31:0] o3; wire o3_vld;
  wire [31:0] o4; wire o4_vld;
  wire [31:0] o5; wire o5_vld;
  wire [31:0] o6; wire o6_vld;
  wire [31:0] o7; wire o7_vld;
  wire [31:0] o8; wire o8_vld;
  wire [63:0] inbits = {inw1, inw0};
  hk_pb_6432_v core (
    .ap_clk(s_axi_aclk), .ap_rst(~s_axi_aresetn), .ap_start(start_pend),
    .ap_done(ap_done), .ap_idle(ap_idle), .ap_ready(ap_ready),
    .input_1(inbits[47:0]), .input_1_ap_vld(start_pend),
    .layer6_out_0(o0), .layer6_out_0_ap_vld(o0_vld),
    .layer6_out_1(o1), .layer6_out_1_ap_vld(o1_vld),
    .layer6_out_2(o2), .layer6_out_2_ap_vld(o2_vld),
    .layer6_out_3(o3), .layer6_out_3_ap_vld(o3_vld),
    .layer6_out_4(o4), .layer6_out_4_ap_vld(o4_vld),
    .layer6_out_5(o5), .layer6_out_5_ap_vld(o5_vld),
    .layer6_out_6(o6), .layer6_out_6_ap_vld(o6_vld),
    .layer6_out_7(o7), .layer6_out_7_ap_vld(o7_vld),
    .layer6_out_8(o8), .layer6_out_8_ap_vld(o8_vld)
  );

  // argmax boru hatti (isaretli; sag yalnizca kesin buyukse secilir -> esitlikte en kucuk indeks)
  always @(posedge s_axi_aclk) begin
    v1_0 <= (s1 > s0) ? s1 : s0; i1_0 <= (s1 > s0) ? 4'd1 : 4'd0;
    v1_1 <= (s3 > s2) ? s3 : s2; i1_1 <= (s3 > s2) ? 4'd3 : 4'd2;
    v1_2 <= (s5 > s4) ? s5 : s4; i1_2 <= (s5 > s4) ? 4'd5 : 4'd4;
    v1_3 <= (s7 > s6) ? s7 : s6; i1_3 <= (s7 > s6) ? 4'd7 : 4'd6;
    v1_4 <= s8; i1_4 <= 4'd8;
    v2_0 <= (v1_1 > v1_0) ? v1_1 : v1_0; i2_0 <= (v1_1 > v1_0) ? i1_1 : i1_0;
    v2_1 <= (v1_3 > v1_2) ? v1_3 : v1_2; i2_1 <= (v1_3 > v1_2) ? i1_3 : i1_2;
    v2_2 <= v1_4; i2_2 <= i1_4;
    v3_0 <= (v2_1 > v2_0) ? v2_1 : v2_0; i3_0 <= (v2_1 > v2_0) ? i2_1 : i2_0;
    v3_1 <= v2_2; i3_1 <= i2_2;
    v4_0 <= (v3_1 > v3_0) ? v3_1 : v3_0; i4_0 <= (v3_1 > v3_0) ? i3_1 : i3_0;
  end

  integer b;
  reg [31:0] word;
  reg [3:0] idx;
  always @(posedge s_axi_aclk) begin
    if (!s_axi_aresetn) begin
      s_axi_awready <= 1'b0; s_axi_wready <= 1'b0; s_axi_bvalid <= 1'b0;
      aw_hold <= 1'b0; w_hold <= 1'b0;
      inw0 <= 32'd0; inw1 <= 32'd0; outreg <= 32'd0; cnt <= 32'd0;
      got <= 9'd0; start_pend <= 1'b0; busy <= 1'b0; p <= 0;
    end else begin
      s_axi_awready <= 1'b0;
      s_axi_wready  <= 1'b0;
      p <= {p[3:0], 1'b0};
      if (busy || (|p)) cnt <= cnt + 32'd1;
      if (start_pend && ap_ready) start_pend <= 1'b0;
      if (busy && o0_vld) begin s0 <= o0; got[0] <= 1'b1; end
      if (busy && o1_vld) begin s1 <= o1; got[1] <= 1'b1; end
      if (busy && o2_vld) begin s2 <= o2; got[2] <= 1'b1; end
      if (busy && o3_vld) begin s3 <= o3; got[3] <= 1'b1; end
      if (busy && o4_vld) begin s4 <= o4; got[4] <= 1'b1; end
      if (busy && o5_vld) begin s5 <= o5; got[5] <= 1'b1; end
      if (busy && o6_vld) begin s6 <= o6; got[6] <= 1'b1; end
      if (busy && o7_vld) begin s7 <= o7; got[7] <= 1'b1; end
      if (busy && o8_vld) begin s8 <= o8; got[8] <= 1'b1; end
      if (busy && (&got)) begin   // butun puanlar geldi: argmax boru hatti baslar
        busy <= 1'b0; got <= 9'd0; p[0] <= 1'b1;
      end
      if (p[4]) outreg <= {1'b1, 27'd0, i4_0};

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
            start_pend <= 1'b1; busy <= 1'b1; got <= 9'd0; cnt <= 32'd0; p <= 0;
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
          4'd8: s_axi_rdata <= s2;
          4'd9: s_axi_rdata <= s3;
          4'd10: s_axi_rdata <= s4;
          4'd11: s_axi_rdata <= s5;
          4'd12: s_axi_rdata <= s6;
          4'd13: s_axi_rdata <= s7;
          4'd14: s_axi_rdata <= s8;
          default: s_axi_rdata <= 32'd0;
        endcase
        s_axi_rvalid <= 1'b1;
      end else if (s_axi_rvalid && s_axi_rready) begin
        s_axi_rvalid <= 1'b0;
      end
    end
  end
endmodule
