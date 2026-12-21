// Otomatik uretildi: gen/gen_hk.py. YALNIZCA bulut benzetimi icin: hk_ll_lin4 ile ayni portlu davranissal sahte cekirdek
// (tamsayi basvurusu gen_klasik_c.forward_int ile ayni hesap, 5 cevrim gecikme, ap_ready = ap_start). Karta gitmez.
module hk_ll_lin4 (
  input wire ap_clk, input wire ap_rst, input wire ap_start,
  output wire ap_done, output wire ap_idle, output wire ap_ready,
  input wire [63:0] input_1, input wire input_1_ap_vld,
  output wire [31:0] layer2_out_0, output wire layer2_out_0_ap_vld,
  output wire [31:0] layer2_out_1, output wire layer2_out_1_ap_vld,
  output wire [31:0] layer2_out_2, output wire layer2_out_2_ap_vld,
  output wire [31:0] layer2_out_3, output wire layer2_out_3_ap_vld
);
  assign ap_idle = 1'b1;
  assign ap_ready = ap_start;
  reg [5:0] v = 0;
  reg signed [63:0] r [0:5][0:3];
  integer i, j;
  reg signed [63:0] h0 [0:7];
  reg signed [63:0] h1 [0:7];
  reg signed [63:0] acc;
  always @(posedge ap_clk) begin
    if (ap_rst) v <= 0;
    else begin
      v <= {v[5-1:0], ap_start & input_1_ap_vld};
      for (i = 5; i > 0; i = i - 1)
        for (j = 0; j < 4; j = j + 1) r[i][j] <= r[i-1][j];
      if (ap_start & input_1_ap_vld) begin
        for (j = 0; j < 8; j = j + 1) h0[j] = $signed(input_1[8*j +: 8]);
        acc = (((2) * h0[1] + (3) * h0[3] + (2) * h0[6] + (-1) * h0[7]) <<< 4) + 64'sd984;
        r[0][0] <= acc <<< 6;
        acc = (((2) * h0[0] + (3) * h0[2] + (-3) * h0[4] + (-2) * h0[5] + (1) * h0[6]) <<< 4) + 64'sd115;
        r[0][1] <= acc <<< 6;
        acc = (((-3) * h0[1] + (-7) * h0[3] + (1) * h0[5] + (-3) * h0[6] + (3) * h0[7]) <<< 4) - 64'sd988;
        r[0][2] <= acc <<< 6;
        acc = (((-1) * h0[0] + (-2) * h0[2] + (2) * h0[3] + (3) * h0[4] + (2) * h0[5] + (-1) * h0[6]) <<< 4) + 64'sd279;
        r[0][3] <= acc <<< 6;
      end
    end
  end
  assign ap_done = v[5];
  assign layer2_out_0 = r[5][0][31:0];
  assign layer2_out_0_ap_vld = v[5];
  assign layer2_out_1 = r[5][1][31:0];
  assign layer2_out_1_ap_vld = v[5];
  assign layer2_out_2 = r[5][2][31:0];
  assign layer2_out_2_ap_vld = v[5];
  assign layer2_out_3 = r[5][3][31:0];
  assign layer2_out_3_ap_vld = v[5];
endmodule
