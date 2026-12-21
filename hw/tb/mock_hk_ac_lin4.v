// Otomatik uretildi: gen/gen_hk.py. YALNIZCA bulut benzetimi icin: hk_ac_lin4 ile ayni portlu davranissal sahte cekirdek
// (tamsayi basvurusu gen_klasik_c.forward_int ile ayni hesap, 4 cevrim gecikme, ap_ready = ap_start). Karta gitmez.
module hk_ac_lin4 (
  input wire ap_clk, input wire ap_rst, input wire ap_start,
  output wire ap_done, output wire ap_idle, output wire ap_ready,
  input wire [47:0] input_1, input wire input_1_ap_vld,
  output wire [31:0] layer2_out_0, output wire layer2_out_0_ap_vld,
  output wire [31:0] layer2_out_1, output wire layer2_out_1_ap_vld,
  output wire [31:0] layer2_out_2, output wire layer2_out_2_ap_vld
);
  assign ap_idle = 1'b1;
  assign ap_ready = ap_start;
  reg [4:0] v = 0;
  reg signed [63:0] r [0:4][0:2];
  integer i, j;
  reg signed [63:0] h0 [0:5];
  reg signed [63:0] h1 [0:5];
  reg signed [63:0] acc;
  always @(posedge ap_clk) begin
    if (ap_rst) v <= 0;
    else begin
      v <= {v[4-1:0], ap_start & input_1_ap_vld};
      for (i = 4; i > 0; i = i - 1)
        for (j = 0; j < 3; j = j + 1) r[i][j] <= r[i-1][j];
      if (ap_start & input_1_ap_vld) begin
        for (j = 0; j < 6; j = j + 1) h0[j] = $signed(input_1[8*j +: 8]);
        acc = (((-3) * h0[1] + (1) * h0[4] + (-5) * h0[5]) <<< 5) + 64'sd1529;
        r[0][0] <= acc <<< 6;
        acc = (((-2) * h0[4] + (-1) * h0[5]) <<< 5) - 64'sd2729;
        r[0][1] <= acc <<< 6;
        acc = (((3) * h0[1] + (-1) * h0[4] + (5) * h0[5]) <<< 5) + 64'sd2094;
        r[0][2] <= acc <<< 6;
      end
    end
  end
  assign ap_done = v[4];
  assign layer2_out_0 = r[4][0][31:0];
  assign layer2_out_0_ap_vld = v[4];
  assign layer2_out_1 = r[4][1][31:0];
  assign layer2_out_1_ap_vld = v[4];
  assign layer2_out_2 = r[4][2][31:0];
  assign layer2_out_2_ap_vld = v[4];
endmodule
