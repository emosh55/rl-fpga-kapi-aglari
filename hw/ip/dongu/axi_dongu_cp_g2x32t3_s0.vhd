-- Otomatik uretildi: gen/gen_dongu.py (commit f11ca43). Elle degistirmeyin.
-- Yonga ustu dongu: CartPole fizigi (gen/fizik_sabit.py, Q8.24) + termometre + kapi agi (CartPole-v1 G-2x32_k16_tau3_s0,
-- giris 64 bit, katmanlar [32, 32]) + bolum denetcisi. Kayit haritasi gen/gen_dongu.py basinda.
-- Adim 37 cevrim (ph 0..36), karar gecikmesi 5 cevrim, 4 carpma birimi, carpma gecikmesi 4.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity axi_dongu_cp_g2x32t3_s0 is
  generic (C_S_AXI_ADDR_WIDTH : integer := 7);
  port (
    s_axi_aclk    : in  std_logic;
    s_axi_aresetn : in  std_logic;
    s_axi_awaddr  : in  std_logic_vector(C_S_AXI_ADDR_WIDTH-1 downto 0);
    s_axi_awprot  : in  std_logic_vector(2 downto 0);
    s_axi_awvalid : in  std_logic;
    s_axi_awready : out std_logic;
    s_axi_wdata   : in  std_logic_vector(31 downto 0);
    s_axi_wstrb   : in  std_logic_vector(3 downto 0);
    s_axi_wvalid  : in  std_logic;
    s_axi_wready  : out std_logic;
    s_axi_bresp   : out std_logic_vector(1 downto 0);
    s_axi_bvalid  : out std_logic;
    s_axi_bready  : in  std_logic;
    s_axi_araddr  : in  std_logic_vector(C_S_AXI_ADDR_WIDTH-1 downto 0);
    s_axi_arprot  : in  std_logic_vector(2 downto 0);
    s_axi_arvalid : in  std_logic;
    s_axi_arready : out std_logic;
    s_axi_rdata   : out std_logic_vector(31 downto 0);
    s_axi_rresp   : out std_logic_vector(1 downto 0);
    s_axi_rvalid  : out std_logic;
    s_axi_rready  : in  std_logic
  );
  attribute X_INTERFACE_INFO      : string;
  attribute X_INTERFACE_PARAMETER : string;
  attribute X_INTERFACE_INFO      of s_axi_aclk    : signal is "xilinx.com:signal:clock:1.0 s_axi_aclk CLK";
  attribute X_INTERFACE_PARAMETER of s_axi_aclk    : signal is "ASSOCIATED_BUSIF S_AXI, ASSOCIATED_RESET s_axi_aresetn";
  attribute X_INTERFACE_INFO      of s_axi_aresetn : signal is "xilinx.com:signal:reset:1.0 s_axi_aresetn RST";
  attribute X_INTERFACE_PARAMETER of s_axi_aresetn : signal is "POLARITY ACTIVE_LOW";
  attribute X_INTERFACE_INFO      of s_axi_awaddr  : signal is "xilinx.com:interface:aximm:1.0 S_AXI AWADDR";
  attribute X_INTERFACE_PARAMETER of s_axi_awaddr  : signal is "PROTOCOL AXI4LITE, DATA_WIDTH 32";
  attribute X_INTERFACE_INFO      of s_axi_awprot  : signal is "xilinx.com:interface:aximm:1.0 S_AXI AWPROT";
  attribute X_INTERFACE_INFO      of s_axi_awvalid : signal is "xilinx.com:interface:aximm:1.0 S_AXI AWVALID";
  attribute X_INTERFACE_INFO      of s_axi_awready : signal is "xilinx.com:interface:aximm:1.0 S_AXI AWREADY";
  attribute X_INTERFACE_INFO      of s_axi_wdata   : signal is "xilinx.com:interface:aximm:1.0 S_AXI WDATA";
  attribute X_INTERFACE_INFO      of s_axi_wstrb   : signal is "xilinx.com:interface:aximm:1.0 S_AXI WSTRB";
  attribute X_INTERFACE_INFO      of s_axi_wvalid  : signal is "xilinx.com:interface:aximm:1.0 S_AXI WVALID";
  attribute X_INTERFACE_INFO      of s_axi_wready  : signal is "xilinx.com:interface:aximm:1.0 S_AXI WREADY";
  attribute X_INTERFACE_INFO      of s_axi_bresp   : signal is "xilinx.com:interface:aximm:1.0 S_AXI BRESP";
  attribute X_INTERFACE_INFO      of s_axi_bvalid  : signal is "xilinx.com:interface:aximm:1.0 S_AXI BVALID";
  attribute X_INTERFACE_INFO      of s_axi_bready  : signal is "xilinx.com:interface:aximm:1.0 S_AXI BREADY";
  attribute X_INTERFACE_INFO      of s_axi_araddr  : signal is "xilinx.com:interface:aximm:1.0 S_AXI ARADDR";
  attribute X_INTERFACE_INFO      of s_axi_arprot  : signal is "xilinx.com:interface:aximm:1.0 S_AXI ARPROT";
  attribute X_INTERFACE_INFO      of s_axi_arvalid : signal is "xilinx.com:interface:aximm:1.0 S_AXI ARVALID";
  attribute X_INTERFACE_INFO      of s_axi_arready : signal is "xilinx.com:interface:aximm:1.0 S_AXI ARREADY";
  attribute X_INTERFACE_INFO      of s_axi_rdata   : signal is "xilinx.com:interface:aximm:1.0 S_AXI RDATA";
  attribute X_INTERFACE_INFO      of s_axi_rresp   : signal is "xilinx.com:interface:aximm:1.0 S_AXI RRESP";
  attribute X_INTERFACE_INFO      of s_axi_rvalid  : signal is "xilinx.com:interface:aximm:1.0 S_AXI RVALID";
  attribute X_INTERFACE_INFO      of s_axi_rready  : signal is "xilinx.com:interface:aximm:1.0 S_AXI RREADY";
end entity;

architecture rtl of axi_dongu_cp_g2x32t3_s0 is
  type sarr is array (natural range <>) of signed(31 downto 0);
  type prod_arr is array (0 to 4 - 1) of signed(63 downto 0);
  type in_arr is array (0 to 4 - 1) of signed(31 downto 0);
  type score_arr is array (0 to 1) of unsigned(15 downto 0);

  -- (p + 2^(f-1)) >> f, 32 bite (gen/fizik_sabit.py mul ile ayni)
  function yuv(p : signed(63 downto 0); f : natural) return signed is
    variable q : signed(63 downto 0);
  begin
    q := p + shift_left(to_signed(1, 64), f - 1);
    return resize(shift_right(q, f), 32);
  end function;

  function b2l(b : boolean) return std_logic is
  begin
    if b then return '1'; else return '0'; end if;
  end function;

  -- durum ve baslangic
  signal s_x, s_xd, s_th, s_thd : signed(31 downto 0) := (others => '0');
  signal i_x, i_xd, i_th, i_thd : signed(31 downto 0) := (others => '0');
  signal r_cp1, r_cp2, r_cs, r_csk, r_gs, r_ks, r_ks2, r_nR, r_nth, r_nthd, r_num, r_nx, r_nxd, r_omk, r_r, r_s2, r_sn, r_sp, r_t1, r_temp, r_th2, r_th3, r_thacc, r_thd2, r_xdt : signed(31 downto 0) := (others => '0');
  signal fa : signed(31 downto 0) := (others => '0');
  -- carpma birimleri
  signal ua, ub : in_arr := (others => (others => '0'));
  signal um0 : prod_arr := (others => (others => '0'));
  signal um1 : prod_arr := (others => (others => '0'));
  attribute use_dsp : string;
  attribute use_dsp of um0 : signal is "yes";

  -- bolum denetcisi
  signal ph    : integer range 0 to 255 := 0;
  signal busy, fin, fell : std_logic := '0';
  signal nstep : unsigned(9 downto 0) := (others => '0');
  signal maxn  : unsigned(9 downto 0) := to_unsigned(500, 10);
  signal cyc   : unsigned(31 downto 0) := (others => '0');
  signal alog  : std_logic_vector(511 downto 0) := (others => '0');
  signal act   : std_logic := '0';
  signal start_req : std_logic := '0';

  -- karar
  signal bits_q : std_logic_vector(64 - 1 downto 0) := (others => '0');
  signal s_q : score_arr := (others => (others => '0'));
  signal l1 : std_logic_vector(31 downto 0);
  signal l2 : std_logic_vector(31 downto 0);
  signal g_q : std_logic_vector(31 downto 0) := (others => '0');
  signal pc0_0_0_0 : unsigned(1 downto 0);
  signal pc0_0_0_1 : unsigned(1 downto 0);
  signal pc0_0_0_2 : unsigned(1 downto 0);
  signal pc0_0_0_3 : unsigned(1 downto 0);
  signal pc0_0_0_4 : unsigned(1 downto 0);
  signal pc0_0_0_5 : unsigned(1 downto 0);
  signal pc0_0_0_6 : unsigned(1 downto 0);
  signal pc0_0_0_7 : unsigned(1 downto 0);
  signal pc0_0_1_0 : unsigned(2 downto 0);
  signal pc0_0_1_1 : unsigned(2 downto 0);
  signal pc0_0_1_2 : unsigned(2 downto 0);
  signal pc0_0_1_3 : unsigned(2 downto 0);
  signal pc0_0_2_0 : unsigned(3 downto 0);
  signal pc0_0_2_1 : unsigned(3 downto 0);
  signal pc0_0_3_0 : unsigned(4 downto 0);
  signal cq0_0 : unsigned(4 downto 0) := (others => '0');
  signal pc1_0_0_0 : unsigned(1 downto 0);
  signal pc1_0_0_1 : unsigned(1 downto 0);
  signal pc1_0_0_2 : unsigned(1 downto 0);
  signal pc1_0_0_3 : unsigned(1 downto 0);
  signal pc1_0_0_4 : unsigned(1 downto 0);
  signal pc1_0_0_5 : unsigned(1 downto 0);
  signal pc1_0_0_6 : unsigned(1 downto 0);
  signal pc1_0_0_7 : unsigned(1 downto 0);
  signal pc1_0_1_0 : unsigned(2 downto 0);
  signal pc1_0_1_1 : unsigned(2 downto 0);
  signal pc1_0_1_2 : unsigned(2 downto 0);
  signal pc1_0_1_3 : unsigned(2 downto 0);
  signal pc1_0_2_0 : unsigned(3 downto 0);
  signal pc1_0_2_1 : unsigned(3 downto 0);
  signal pc1_0_3_0 : unsigned(4 downto 0);
  signal cq1_0 : unsigned(4 downto 0) := (others => '0');

  -- AXI
  signal awready, wready, bvalid, arready, rvalid : std_logic := '0';
  signal aw_hold, w_hold : std_logic := '0';
  signal awaddr_q : std_logic_vector(C_S_AXI_ADDR_WIDTH-1 downto 0) := (others => '0');
  signal wdata_q  : std_logic_vector(31 downto 0) := (others => '0');
  signal rdata    : std_logic_vector(31 downto 0) := (others => '0');
begin
  s_axi_awready <= awready;
  s_axi_wready  <= wready;
  s_axi_bvalid  <= bvalid;
  s_axi_bresp   <= "00";
  s_axi_arready <= arready;
  s_axi_rvalid  <= rvalid;
  s_axi_rresp   <= "00";
  s_axi_rdata   <= rdata;

  -- kapi katmanlari (kombinasyonel, bits_q'dan)
  l1(0) <= not (bits_q(6) and bits_q(5));
  l1(1) <= not bits_q(43) and bits_q(14);
  l1(2) <= not bits_q(13);
  l1(3) <= not (bits_q(8) or bits_q(27));
  l1(4) <= not (bits_q(10) and bits_q(26));
  l1(5) <= not bits_q(60);
  l1(6) <= bits_q(17) xor bits_q(22);
  l1(7) <= not (bits_q(15) and bits_q(9));
  l1(8) <= bits_q(32);
  l1(9) <= bits_q(35);
  l1(10) <= not bits_q(42) and bits_q(21);
  l1(11) <= bits_q(0) or bits_q(1);
  l1(12) <= not (bits_q(34) or bits_q(40));
  l1(13) <= bits_q(33);
  l1(14) <= not bits_q(25);
  l1(15) <= not (bits_q(16) and bits_q(57));
  l1(16) <= bits_q(29);
  l1(17) <= not bits_q(55);
  l1(18) <= not bits_q(62);
  l1(19) <= not (bits_q(58) or bits_q(63));
  l1(20) <= bits_q(38) and bits_q(36);
  l1(21) <= bits_q(30) and not bits_q(45);
  l1(22) <= not bits_q(19) and bits_q(18);
  l1(23) <= bits_q(7) or not bits_q(28);
  l1(24) <= bits_q(12) xor bits_q(23);
  l1(25) <= bits_q(52) and bits_q(49);
  l1(26) <= bits_q(59);
  l1(27) <= not bits_q(61);
  l1(28) <= not bits_q(51);
  l1(29) <= not bits_q(47) and bits_q(20);
  l1(30) <= bits_q(2) or bits_q(4);
  l1(31) <= not (bits_q(53) or bits_q(54));
  l2(0) <= not (l1(20) or l1(11));
  l2(1) <= l1(24) and not l1(3);
  l2(2) <= l1(7) xor l1(22);
  l2(3) <= not (l1(30) or l1(20));
  l2(4) <= l1(0) and l1(12);
  l2(5) <= l1(17);
  l2(6) <= l1(5);
  l2(7) <= l1(5) or not l1(23);
  l2(8) <= not l1(26);
  l2(9) <= not (l1(16) xor l1(9));
  l2(10) <= not (l1(16) xor l1(2));
  l2(11) <= not l1(26) or l1(15);
  l2(12) <= l1(19);
  l2(13) <= not l1(25);
  l2(14) <= l1(29);
  l2(15) <= not l1(8) and l1(12);
  l2(16) <= not l1(7);
  l2(17) <= l1(23) xor l1(14);
  l2(18) <= not l1(27);
  l2(19) <= l1(11);
  l2(20) <= not l1(4);
  l2(21) <= l1(8) xor l1(21);
  l2(22) <= l1(3) xor l1(10);
  l2(23) <= not (l1(18) and l1(15));
  l2(24) <= not l1(19);
  l2(25) <= l1(13) xor l1(10);
  l2(26) <= not l1(28);
  l2(27) <= not l1(0) or l1(6);
  l2(28) <= l1(13) and l1(25);
  l2(29) <= not l1(31);
  l2(30) <= not l1(18);
  l2(31) <= not l1(28);
  pc0_0_0_0 <= resize(unsigned'(0 => g_q(0)), 2) + resize(unsigned'(0 => g_q(1)), 2);
  pc0_0_0_1 <= resize(unsigned'(0 => g_q(2)), 2) + resize(unsigned'(0 => g_q(3)), 2);
  pc0_0_0_2 <= resize(unsigned'(0 => g_q(4)), 2) + resize(unsigned'(0 => g_q(5)), 2);
  pc0_0_0_3 <= resize(unsigned'(0 => g_q(6)), 2) + resize(unsigned'(0 => g_q(7)), 2);
  pc0_0_0_4 <= resize(unsigned'(0 => g_q(8)), 2) + resize(unsigned'(0 => g_q(9)), 2);
  pc0_0_0_5 <= resize(unsigned'(0 => g_q(10)), 2) + resize(unsigned'(0 => g_q(11)), 2);
  pc0_0_0_6 <= resize(unsigned'(0 => g_q(12)), 2) + resize(unsigned'(0 => g_q(13)), 2);
  pc0_0_0_7 <= resize(unsigned'(0 => g_q(14)), 2) + resize(unsigned'(0 => g_q(15)), 2);
  pc0_0_1_0 <= resize(pc0_0_0_0, 3) + resize(pc0_0_0_1, 3);
  pc0_0_1_1 <= resize(pc0_0_0_2, 3) + resize(pc0_0_0_3, 3);
  pc0_0_1_2 <= resize(pc0_0_0_4, 3) + resize(pc0_0_0_5, 3);
  pc0_0_1_3 <= resize(pc0_0_0_6, 3) + resize(pc0_0_0_7, 3);
  pc0_0_2_0 <= resize(pc0_0_1_0, 4) + resize(pc0_0_1_1, 4);
  pc0_0_2_1 <= resize(pc0_0_1_2, 4) + resize(pc0_0_1_3, 4);
  pc0_0_3_0 <= resize(pc0_0_2_0, 5) + resize(pc0_0_2_1, 5);
  pc1_0_0_0 <= resize(unsigned'(0 => g_q(16)), 2) + resize(unsigned'(0 => g_q(17)), 2);
  pc1_0_0_1 <= resize(unsigned'(0 => g_q(18)), 2) + resize(unsigned'(0 => g_q(19)), 2);
  pc1_0_0_2 <= resize(unsigned'(0 => g_q(20)), 2) + resize(unsigned'(0 => g_q(21)), 2);
  pc1_0_0_3 <= resize(unsigned'(0 => g_q(22)), 2) + resize(unsigned'(0 => g_q(23)), 2);
  pc1_0_0_4 <= resize(unsigned'(0 => g_q(24)), 2) + resize(unsigned'(0 => g_q(25)), 2);
  pc1_0_0_5 <= resize(unsigned'(0 => g_q(26)), 2) + resize(unsigned'(0 => g_q(27)), 2);
  pc1_0_0_6 <= resize(unsigned'(0 => g_q(28)), 2) + resize(unsigned'(0 => g_q(29)), 2);
  pc1_0_0_7 <= resize(unsigned'(0 => g_q(30)), 2) + resize(unsigned'(0 => g_q(31)), 2);
  pc1_0_1_0 <= resize(pc1_0_0_0, 3) + resize(pc1_0_0_1, 3);
  pc1_0_1_1 <= resize(pc1_0_0_2, 3) + resize(pc1_0_0_3, 3);
  pc1_0_1_2 <= resize(pc1_0_0_4, 3) + resize(pc1_0_0_5, 3);
  pc1_0_1_3 <= resize(pc1_0_0_6, 3) + resize(pc1_0_0_7, 3);
  pc1_0_2_0 <= resize(pc1_0_1_0, 4) + resize(pc1_0_1_1, 4);
  pc1_0_2_1 <= resize(pc1_0_1_2, 4) + resize(pc1_0_1_3, 4);
  pc1_0_3_0 <= resize(pc1_0_2_0, 5) + resize(pc1_0_2_1, 5);

  -- karar boru hatti, serbest kosar: ph0 sonunda bits_q, ph1 g_q, ph2 parca toplamlari, ph3 s_q, ph4 sonunda eylem
  process (s_axi_aclk)
  begin
    if rising_edge(s_axi_aclk) then
      bits_q(0) <= b2l(s_x > to_signed(-5775875, 32));
      bits_q(1) <= b2l(s_x > to_signed(-5549867, 32));
      bits_q(2) <= b2l(s_x > to_signed(-5377461, 32));
      bits_q(3) <= b2l(s_x > to_signed(-5261767, 32));
      bits_q(4) <= b2l(s_x > to_signed(-5166736, 32));
      bits_q(5) <= b2l(s_x > to_signed(-5084415, 32));
      bits_q(6) <= b2l(s_x > to_signed(-5010877, 32));
      bits_q(7) <= b2l(s_x > to_signed(-4926011, 32));
      bits_q(8) <= b2l(s_x > to_signed(-4831736, 32));
      bits_q(9) <= b2l(s_x > to_signed(-4708227, 32));
      bits_q(10) <= b2l(s_x > to_signed(-4527149, 32));
      bits_q(11) <= b2l(s_x > to_signed(-4278480, 32));
      bits_q(12) <= b2l(s_x > to_signed(-3915210, 32));
      bits_q(13) <= b2l(s_x > to_signed(-3382362, 32));
      bits_q(14) <= b2l(s_x > to_signed(-2576892, 32));
      bits_q(15) <= b2l(s_x > to_signed(-755934, 32));
      bits_q(16) <= b2l(s_xd > to_signed(-3870578, 32));
      bits_q(17) <= b2l(s_xd > to_signed(-3339098, 32));
      bits_q(18) <= b2l(s_xd > to_signed(-3112560, 32));
      bits_q(19) <= b2l(s_xd > to_signed(-2809093, 32));
      bits_q(20) <= b2l(s_xd > to_signed(-2574014, 32));
      bits_q(21) <= b2l(s_xd > to_signed(-893416, 32));
      bits_q(22) <= b2l(s_xd > to_signed(-587103, 32));
      bits_q(23) <= b2l(s_xd > to_signed(-324030, 32));
      bits_q(24) <= b2l(s_xd > to_signed(-34832, 32));
      bits_q(25) <= b2l(s_xd > to_signed(97816, 32));
      bits_q(26) <= b2l(s_xd > to_signed(349048, 32));
      bits_q(27) <= b2l(s_xd > to_signed(532485, 32));
      bits_q(28) <= b2l(s_xd > to_signed(719165, 32));
      bits_q(29) <= b2l(s_xd > to_signed(2446362, 32));
      bits_q(30) <= b2l(s_xd > to_signed(2946424, 32));
      bits_q(31) <= b2l(s_xd > to_signed(3441404, 32));
      bits_q(32) <= b2l(s_th > to_signed(-120671, 32));
      bits_q(33) <= b2l(s_th > to_signed(-81751, 32));
      bits_q(34) <= b2l(s_th > to_signed(-63044, 32));
      bits_q(35) <= b2l(s_th > to_signed(-47415, 32));
      bits_q(36) <= b2l(s_th > to_signed(-32909, 32));
      bits_q(37) <= b2l(s_th > to_signed(-19008, 32));
      bits_q(38) <= b2l(s_th > to_signed(-5268, 32));
      bits_q(39) <= b2l(s_th > to_signed(8468, 32));
      bits_q(40) <= b2l(s_th > to_signed(22821, 32));
      bits_q(41) <= b2l(s_th > to_signed(36485, 32));
      bits_q(42) <= b2l(s_th > to_signed(49803, 32));
      bits_q(43) <= b2l(s_th > to_signed(63183, 32));
      bits_q(44) <= b2l(s_th > to_signed(77114, 32));
      bits_q(45) <= b2l(s_th > to_signed(93200, 32));
      bits_q(46) <= b2l(s_th > to_signed(116957, 32));
      bits_q(47) <= b2l(s_th > to_signed(199678, 32));
      bits_q(48) <= b2l(s_thd > to_signed(-5421359, 32));
      bits_q(49) <= b2l(s_thd > to_signed(-4828875, 32));
      bits_q(50) <= b2l(s_thd > to_signed(-3987760, 32));
      bits_q(51) <= b2l(s_thd > to_signed(-2511551, 32));
      bits_q(52) <= b2l(s_thd > to_signed(-1171232, 32));
      bits_q(53) <= b2l(s_thd > to_signed(-855036, 32));
      bits_q(54) <= b2l(s_thd > to_signed(-623154, 32));
      bits_q(55) <= b2l(s_thd > to_signed(-302881, 32));
      bits_q(56) <= b2l(s_thd > to_signed(-67524, 32));
      bits_q(57) <= b2l(s_thd > to_signed(310115, 32));
      bits_q(58) <= b2l(s_thd > to_signed(815335, 32));
      bits_q(59) <= b2l(s_thd > to_signed(1843924, 32));
      bits_q(60) <= b2l(s_thd > to_signed(3497516, 32));
      bits_q(61) <= b2l(s_thd > to_signed(4047972, 32));
      bits_q(62) <= b2l(s_thd > to_signed(4475659, 32));
      bits_q(63) <= b2l(s_thd > to_signed(4970642, 32));
      g_q <= l2;
      cq0_0 <= pc0_0_3_0;
      cq1_0 <= pc1_0_3_0;
      s_q(0) <= resize(cq0_0, 16);
      s_q(1) <= resize(cq1_0, 16);
    end if;
  end process;

  -- carpma birimleri: ua/ub (ph t) -> um0 (t+1) -> ... -> hedef yakalama (t+4-1), hedef t+4'te okunur
  process (s_axi_aclk)
  begin
    if rising_edge(s_axi_aclk) then
      for u in 0 to 4 - 1 loop
        um0(u) <= ua(u) * ub(u);
      end loop;
      um1 <= um0;
    end if;
  end process;

  -- bolum denetcisi + fizik cizelgesi + AXI yazma
  process (s_axi_aclk)
    variable idx : integer;
    variable dus : boolean;
  begin
    if rising_edge(s_axi_aclk) then
      if s_axi_aresetn = '0' then
        awready <= '0'; wready <= '0'; bvalid <= '0'; aw_hold <= '0'; w_hold <= '0';
        busy <= '0'; fin <= '0'; fell <= '0'; ph <= 0; nstep <= (others => '0'); maxn <= to_unsigned(500, 10);
        cyc <= (others => '0'); start_req <= '0';
      else
        awready <= '0';
        wready  <= '0';

        if busy = '1' then
          cyc <= cyc + 1;
          if ph = 5 - 1 then              -- eylem: s_q ph3 sonunda hazir, ph4'te karsilastir
            if s_q(1) > s_q(0) then           -- esitlikte en kucuk indeks (0)
              act <= '1'; fa <= to_signed(152520145, 32); alog(to_integer(nstep)) <= '1';
            else
              act <= '0'; fa <= -to_signed(152520145, 32); alog(to_integer(nstep)) <= '0';
            end if;
          end if;
          case ph is
        when 0 =>
          ua(0) <= s_th; ub(0) <= s_th;
          ua(1) <= s_thd; ub(1) <= s_thd;
          ua(2) <= s_xd; ub(2) <= to_signed(42949673, 32);
          ua(3) <= s_thd; ub(3) <= to_signed(42949673, 32);
        when 3 =>
          r_th2 <= yuv(um1(0), 24);
          r_thd2 <= yuv(um1(1), 24);
          r_nx <= s_x + yuv(um1(2), 31);
          r_nth <= s_th + yuv(um1(3), 31);
        when 4 =>
          ua(0) <= s_th; ub(0) <= r_th2;
          ua(1) <= r_th2; ub(1) <= to_signed(17895697, 32);
          ua(2) <= r_th2; ub(2) <= to_signed(-2982616, 32);
        when 7 =>
          r_th3 <= yuv(um1(0), 24);
          r_sp <= to_signed(-2796203, 32) + yuv(um1(1), 31);
          r_cp1 <= to_signed(699051, 32) + yuv(um1(2), 31);
        when 8 =>
          ua(0) <= r_th3; ub(0) <= r_sp;
          ua(1) <= r_th2; ub(1) <= r_cp1;
        when 11 =>
          r_sn <= s_th + yuv(um1(0), 24);
          r_cp2 <= to_signed(-8388608, 32) + yuv(um1(1), 24);
        when 12 =>
          ua(0) <= r_th2; ub(0) <= r_cp2;
          ua(1) <= r_sn; ub(1) <= r_sn;
          ua(2) <= r_sn; ub(2) <= to_signed(657666867, 32);
          ua(3) <= r_thd2; ub(3) <= r_sn;
        when 15 =>
          r_cs <= to_signed(16777216, 32) + yuv(um1(0), 24);
          r_s2 <= yuv(um1(1), 24);
          r_gs <= yuv(um1(2), 26);
          r_t1 <= yuv(um1(3), 24);
        when 16 =>
          ua(0) <= r_t1; ub(0) <= to_signed(97612893, 32);
          ua(1) <= r_s2; ub(1) <= to_signed(157132950, 32);
          ua(2) <= r_cs; ub(2) <= to_signed(1952258, 32);
        when 19 =>
          r_temp <= fa + yuv(um1(0), 31);
          r_ks <= yuv(um1(1), 31);
          r_csk <= yuv(um1(2), 31);
        when 20 =>
          ua(0) <= r_cs; ub(0) <= r_temp;
          ua(1) <= r_ks; ub(1) <= r_ks;
          ua(2) <= r_temp; ub(2) <= to_signed(42949673, 32);
          r_omk <= to_signed(16777216, 32) - r_ks;
        when 23 =>
          r_num <= r_gs - yuv(um1(0), 24);
          r_ks2 <= yuv(um1(1), 24);
          r_xdt <= s_xd + yuv(um1(2), 31);
        when 24 =>
          ua(0) <= r_omk; ub(0) <= r_ks2;
          ua(1) <= r_num; ub(1) <= to_signed(864231224, 32);
        when 27 =>
          r_r <= r_omk + yuv(um1(0), 24);
          r_nR <= yuv(um1(1), 29);
        when 28 =>
          ua(0) <= r_nR; ub(0) <= r_r;
        when 31 =>
          r_thacc <= yuv(um1(0), 24);
        when 32 =>
          ua(0) <= r_thacc; ub(0) <= to_signed(42949673, 32);
          ua(1) <= r_thacc; ub(1) <= r_csk;
        when 35 =>
          r_nthd <= s_thd + yuv(um1(0), 31);
          r_nxd <= r_xdt - yuv(um1(1), 24);
            when others => null;
          end case;
          if ph = 36 then               -- taahhut: yeni durum, dusme denetimi
            s_x <= r_nx; s_xd <= r_nxd; s_th <= r_nth; s_thd <= r_nthd;
            nstep <= nstep + 1;
            dus := r_nx > to_signed(40265318, 32) or r_nx < to_signed(-40265318, 32) or
                     r_nth > to_signed(3513811, 32) or r_nth < to_signed(-3513811, 32);
            if dus or nstep + 1 = maxn then
              busy <= '0'; fin <= '1';
              if dus then fell <= '1'; end if;
            end if;
            ph <= 0;
          else
            ph <= ph + 1;
          end if;
        elsif start_req = '1' then
          s_x <= i_x; s_xd <= i_xd; s_th <= i_th; s_thd <= i_thd;
          busy <= '1'; fin <= '0'; fell <= '0'; ph <= 0; nstep <= (others => '0'); cyc <= (others => '0');
          alog <= (others => '0');
        end if;
        start_req <= '0';

        if aw_hold = '0' and s_axi_awvalid = '1' and awready = '0' and bvalid = '0' then
          awready <= '1'; aw_hold <= '1'; awaddr_q <= s_axi_awaddr;
        end if;
        if w_hold = '0' and s_axi_wvalid = '1' and wready = '0' and bvalid = '0' then
          wready <= '1'; w_hold <= '1'; wdata_q <= s_axi_wdata;
        end if;
        if aw_hold = '1' and w_hold = '1' and bvalid = '0' then
          idx := to_integer(unsigned(awaddr_q(C_S_AXI_ADDR_WIDTH-1 downto 2)));
          case idx is
            when 0 => if wdata_q(0) = '1' and busy = '0' then start_req <= '1'; end if;
            when 1 => if busy = '0' then maxn <= unsigned(wdata_q(9 downto 0)); end if;
            when 2 => if busy = '0' then i_x   <= signed(wdata_q); end if;
            when 3 => if busy = '0' then i_xd  <= signed(wdata_q); end if;
            when 4 => if busy = '0' then i_th  <= signed(wdata_q); end if;
            when 5 => if busy = '0' then i_thd <= signed(wdata_q); end if;
            when others => null;
          end case;
          bvalid <= '1'; aw_hold <= '0'; w_hold <= '0';
        end if;
        if bvalid = '1' and s_axi_bready = '1' then
          bvalid <= '0';
        end if;
      end if;
    end if;
  end process;

  -- Okuma kanali
  process (s_axi_aclk)
    variable idx : integer;
  begin
    if rising_edge(s_axi_aclk) then
      if s_axi_aresetn = '0' then
        arready <= '0'; rvalid <= '0'; rdata <= (others => '0');
      else
        arready <= '0';
        if s_axi_arvalid = '1' and arready = '0' and rvalid = '0' then
          arready <= '1';
          idx := to_integer(unsigned(s_axi_araddr(C_S_AXI_ADDR_WIDTH-1 downto 2)));
          case idx is
            when 0 =>
              rdata <= (others => '0');
              rdata(31) <= fin; rdata(30) <= busy or start_req; rdata(29) <= fell;
              rdata(9 downto 0) <= std_logic_vector(nstep);
            when 1 => rdata <= std_logic_vector(resize(maxn, 32));
            when 2 => rdata <= std_logic_vector(s_x);
            when 3 => rdata <= std_logic_vector(s_xd);
            when 4 => rdata <= std_logic_vector(s_th);
            when 5 => rdata <= std_logic_vector(s_thd);
            when 6 => rdata <= std_logic_vector(cyc);
            when 7 => rdata <= x"01050025";
            when 16 to 31 => rdata <= alog(32 * (idx - 16) + 31 downto 32 * (idx - 16));
            when others => rdata <= (others => '0');
          end case;
          rvalid <= '1';
        elsif rvalid = '1' and s_axi_rready = '1' then
          rvalid <= '0';
        end if;
      end if;
    end if;
  end process;
end architecture;
