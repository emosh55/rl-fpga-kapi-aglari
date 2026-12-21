// Otomatik uretildi: gen/gen_mlp_v.py. Elle degistirmeyin.
// swingup_K-16_b8_s0: 5 -> 16 (ReLU, ap_ufixed<8,4>) -> 2, elle yazilmis cekirdek, hls4ml hk_su_16_v ile ayni portlar.
// 1. katman 16 serit x 5 cevrim, 2. katman 16 serit x 2 cevrim; DSP 32.
module hk_su_16_v (
  input wire ap_clk, input wire ap_rst, input wire ap_start,
  output wire ap_done, output wire ap_idle, output wire ap_ready,
  input wire [39:0] input_1, input wire input_1_ap_vld,
  output reg [31:0] layer4_out_0 = 32'd0, output wire layer4_out_0_ap_vld,
  output reg [31:0] layer4_out_1 = 32'd0, output wire layer4_out_1_ap_vld
);

  function signed [7:0] w1rom(input integer s, input integer c);   // serit s, cevrim c: noron s*1 + c/5, giris c%5
    begin
      case (s * 5 + c)
        0: w1rom = 8'sd2;
        1: w1rom = -8'sd28;
        2: w1rom = -8'sd12;
        3: w1rom = -8'sd42;
        4: w1rom = 8'sd3;
        5: w1rom = -8'sd18;
        6: w1rom = -8'sd41;
        7: w1rom = 8'sd41;
        8: w1rom = 8'sd19;
        9: w1rom = 8'sd2;
        10: w1rom = -8'sd19;
        11: w1rom = -8'sd43;
        12: w1rom = -8'sd1;
        13: w1rom = -8'sd43;
        14: w1rom = -8'sd3;
        15: w1rom = -8'sd17;
        16: w1rom = -8'sd28;
        17: w1rom = -8'sd43;
        18: w1rom = -8'sd18;
        19: w1rom = -8'sd22;
        20: w1rom = 8'sd5;
        21: w1rom = -8'sd28;
        22: w1rom = 8'sd18;
        23: w1rom = 8'sd44;
        24: w1rom = -8'sd22;
        25: w1rom = 8'sd13;
        26: w1rom = 8'sd17;
        27: w1rom = -8'sd19;
        28: w1rom = 8'sd26;
        29: w1rom = 8'sd21;
        30: w1rom = 8'sd2;
        31: w1rom = 8'sd3;
        32: w1rom = 8'sd31;
        33: w1rom = 8'sd16;
        34: w1rom = 8'sd27;
        35: w1rom = -8'sd41;
        36: w1rom = -8'sd32;
        37: w1rom = 8'sd28;
        38: w1rom = -8'sd31;
        39: w1rom = 8'sd13;
        40: w1rom = -8'sd24;
        41: w1rom = -8'sd32;
        42: w1rom = 8'sd64;
        43: w1rom = -8'sd40;
        44: w1rom = -8'sd89;
        45: w1rom = 8'sd27;
        46: w1rom = 8'sd27;
        47: w1rom = 8'sd45;
        48: w1rom = 8'sd20;
        49: w1rom = -8'sd6;
        50: w1rom = 8'sd13;
        51: w1rom = -8'sd4;
        52: w1rom = -8'sd5;
        53: w1rom = 8'sd43;
        54: w1rom = -8'sd45;
        55: w1rom = 8'sd10;
        56: w1rom = -8'sd16;
        57: w1rom = -8'sd3;
        58: w1rom = -8'sd24;
        59: w1rom = -8'sd21;
        60: w1rom = 8'sd20;
        61: w1rom = -8'sd8;
        62: w1rom = 8'sd8;
        63: w1rom = -8'sd31;
        64: w1rom = -8'sd35;
        65: w1rom = 8'sd16;
        66: w1rom = 8'sd23;
        67: w1rom = 8'sd32;
        68: w1rom = 8'sd53;
        69: w1rom = -8'sd20;
        70: w1rom = -8'sd28;
        71: w1rom = -8'sd33;
        72: w1rom = 8'sd42;
        73: w1rom = -8'sd45;
        74: w1rom = -8'sd71;
        75: w1rom = -8'sd5;
        76: w1rom = -8'sd31;
        77: w1rom = -8'sd41;
        78: w1rom = -8'sd5;
        79: w1rom = -8'sd4;
        default: w1rom = 8'sd0;
      endcase
    end
  endfunction

  function signed [15:0] b1rom(input integer n);
    begin
      case (n)
        0: b1rom = 16'sd37;
        1: b1rom = -16'sd35;
        2: b1rom = -16'sd797;
        3: b1rom = -16'sd1367;
        4: b1rom = 16'sd1161;
        5: b1rom = 16'sd92;
        6: b1rom = 16'sd1445;
        7: b1rom = -16'sd82;
        8: b1rom = -16'sd840;
        9: b1rom = -16'sd1258;
        10: b1rom = -16'sd465;
        11: b1rom = -16'sd1718;
        12: b1rom = -16'sd616;
        13: b1rom = 16'sd16;
        14: b1rom = -16'sd550;
        15: b1rom = -16'sd1035;
        default: b1rom = 16'sd0;
      endcase
    end
  endfunction

  function signed [7:0] w2rom(input integer s, input integer c);  // serit s: noron s/8, giris (s%8)*2 + c
    begin
      case (s * 2 + c)
        0: w2rom = 8'sd23;
        1: w2rom = -8'sd37;
        2: w2rom = -8'sd39;
        3: w2rom = -8'sd75;
        4: w2rom = 8'sd40;
        5: w2rom = 8'sd28;
        6: w2rom = -8'sd29;
        7: w2rom = 8'sd23;
        8: w2rom = 8'sd110;
        9: w2rom = 8'sd63;
        10: w2rom = 8'sd38;
        11: w2rom = 8'sd108;
        12: w2rom = 8'sd53;
        13: w2rom = -8'sd50;
        14: w2rom = 8'sd74;
        15: w2rom = -8'sd35;
        16: w2rom = -8'sd24;
        17: w2rom = 8'sd39;
        18: w2rom = 8'sd33;
        19: w2rom = 8'sd76;
        20: w2rom = -8'sd36;
        21: w2rom = -8'sd22;
        22: w2rom = 8'sd23;
        23: w2rom = -8'sd33;
        24: w2rom = -8'sd99;
        25: w2rom = -8'sd68;
        26: w2rom = -8'sd38;
        27: w2rom = -8'sd107;
        28: w2rom = -8'sd60;
        29: w2rom = 8'sd50;
        30: w2rom = -8'sd79;
        31: w2rom = 8'sd25;
        default: w2rom = 8'sd0;
      endcase
    end
  endfunction

  function signed [31:0] b2rom(input integer o);
    begin
      case (o)
        0: b2rom = -32'sd1251;
        1: b2rom = 32'sd1060;
        default: b2rom = 32'sd0;
      endcase
    end
  endfunction

  // ---- kontrol ----
  reg busy = 1'b0;
  assign ap_idle = ~busy;
  assign ap_ready = ap_start & input_1_ap_vld & ~busy;
  reg signed [7:0] x [0:4];
  integer i;
  reg i1 = 1'b0;                 // 1. katman veri veriliyor
  reg [3:0] c1 = 0;
  reg i2 = 1'b0;                 // 2. katman veri veriliyor
  reg [1:0] c2 = 0;
  // 1. katman boru hatti kontrolu: asama 1 (A/B), 2 (M), 3 (P), 4 (yeniden olcekleme)
  reg v1_1 = 0, v1_2 = 0, v1_3 = 0;
  reg f1_1 = 0, f1_2 = 0;        // noronun ilk carpimi
  reg e1_1 = 0, e1_2 = 0, e1_3 = 0;   // noronun son carpimi
  reg [1:0] n1_1 = 0, n1_2 = 0, n1_3 = 0;   // serit icindeki noron
  reg son1_1 = 0, son1_2 = 0, son1_3 = 0, son1_4 = 0;   // katmanin son carpimi
  // 2. katman: asama 1 (A/B), 2 (M), 3 (P), 4 (ciftler), 5 (toplam), 6 (cikis)
  reg v2_1 = 0, v2_2 = 0;
  reg f2_1 = 0, f2_2 = 0;
  reg son2_1 = 0, son2_2 = 0, son2_3 = 0, son2_4 = 0, son2_5 = 0, son2_6 = 0;
  assign ap_done = son2_6;

  assign layer4_out_0_ap_vld = son2_6;
  assign layer4_out_1_ap_vld = son2_6;

  wire [7:0] h [0:15];      // ReLU cikisi, ap_ufixed<8,4> (tamsayi 0..255); her eleman tek seridin kaydi
  always @(posedge ap_clk) begin
    if (ap_rst) begin
      busy <= 1'b0; i1 <= 1'b0; i2 <= 1'b0; c1 <= 0; c2 <= 0;
    end else begin
      if (ap_start && input_1_ap_vld && !busy) begin
        for (i = 0; i < 5; i = i + 1) x[i] <= input_1[8*i +: 8];
        busy <= 1'b1; i1 <= 1'b1; c1 <= 0;
      end
      if (i1) begin
        if (c1 == 4) i1 <= 1'b0;
        c1 <= c1 + 1'b1;
      end
      if (son1_4) begin i2 <= 1'b1; c2 <= 0; end
      if (i2) begin
        if (c2 == 1) i2 <= 1'b0;
        c2 <= c2 + 1'b1;
      end
      if (son2_6) busy <= 1'b0;
    end
  end
  always @(posedge ap_clk) begin
    v1_1 <= i1; f1_1 <= i1 && (c1 % 5 == 0); e1_1 <= i1 && (c1 % 5 == 4); n1_1 <= c1 / 5;
    son1_1 <= i1 && (c1 == 4);
    v1_2 <= v1_1; f1_2 <= f1_1; e1_2 <= e1_1; n1_2 <= n1_1; son1_2 <= son1_1;
    v1_3 <= v1_2; e1_3 <= e1_2; n1_3 <= n1_2; son1_3 <= son1_2; son1_4 <= son1_3;
    v2_1 <= i2; f2_1 <= i2 && (c2 == 0); son2_1 <= i2 && (c2 == 1);
    v2_2 <= v2_1; f2_2 <= f2_1; son2_2 <= son2_1; son2_3 <= son2_2; son2_4 <= son2_3; son2_5 <= son2_4;
    son2_6 <= son2_5;
  end

  // ---- 1. katman: 16 serit ----
  wire signed [7:0] xs = x[c1 % 5];
  genvar s, q;
  generate for (s = 0; s < 16; s = s + 1) begin : k1
    reg signed [7:0] a = 0, b = 0;
    (* use_dsp = "yes" *) reg signed [15:0] m = 0;
    (* use_dsp = "yes" *) reg signed [19:0] p = 0;
    always @(posedge ap_clk) begin
      a <= w1rom(s, c1); b <= xs;
      m <= a * b;
      if (v1_2) p <= (f1_2 ? b1rom(s * 1 + n1_2) : p) + m;
    end
    wire [7:0] rq = (p <= 0) ? 8'd0 : (((p + 20'sd32) >>> 6) > 20'sd255) ? 8'd255 : ((p + 20'sd32) >>> 6);
    for (q = 0; q < 1; q = q + 1) begin : hn
      reg [7:0] r = 8'd0;
      always @(posedge ap_clk) if (v1_3 && e1_3 && n1_3 == q) r <= rq;
      assign h[s * 1 + q] = r;
    end
  end endgenerate

  // ---- 2. katman: 16 serit (2 noron x 8 parca) ----
  wire [7:0] hs [0:7];
  generate for (q = 0; q < 8; q = q + 1) begin : hsec
    assign hs[q] = h[q * 2 + c2];
  end endgenerate
  wire signed [19:0] pk [0:15];
  generate for (s = 0; s < 16; s = s + 1) begin : k2
    reg signed [7:0] a = 0;
    reg signed [8:0] b = 0;
    (* use_dsp = "yes" *) reg signed [16:0] m = 0;
    (* use_dsp = "yes" *) reg signed [19:0] p = 0;
    always @(posedge ap_clk) begin
      a <= w2rom(s, c2); b <= {1'b0, hs[s % 8]};
      m <= a * b;
      if (v2_2) p <= (f2_2 ? 0 : p) + m;
    end
    assign pk[s] = p;
  end endgenerate
  // noron basina kismi toplam agaci, sapma, olcek
  wire signed [31:0] t2w [0:1];
  generate for (s = 0; s < 2; s = s + 1) begin : top
    reg signed [31:0] t1 [0:3];
    reg signed [31:0] t2 = 0;
    integer j;
    always @(posedge ap_clk) begin
      for (j = 0; j < 4; j = j + 1)
        t1[j] <= pk[s * 8 + 2 * j] + ((2 * j + 1 < 8) ? pk[s * 8 + 2 * j + 1] : 0);
      t2 <= t1[0] + t1[1] + t1[2] + t1[3];
    end
    assign t2w[s] = t2;
  end endgenerate
  always @(posedge ap_clk) begin
    if (son2_5) begin
      layer4_out_0 <= ((t2w[0] <<< 1) + b2rom(0)) <<< 6;
      layer4_out_1 <= ((t2w[1] <<< 1) + b2rom(1)) <<< 6;
    end
  end
endmodule
