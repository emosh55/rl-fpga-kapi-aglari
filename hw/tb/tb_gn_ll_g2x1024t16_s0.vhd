-- Otomatik uretildi: gen/gen_vhdl.py. axi_gn_ll_g2x1024t16_s0 icin altin vektor testbench'i.
-- GHDL: ghdl -a --std=08 axi_gn_ll_g2x1024t16_s0.vhd tb_gn_ll_g2x1024t16_s0.vhd && ghdl -r --std=08 tb_gn_ll_g2x1024t16_s0 -gGOLDEN=<yol>/golden_lunarlander_G-2x1024_k16_tau16_s0.txt
-- Her satir: W kelime yaz (farkli AW/W siralari), 0x10'u gecerli olana kadar oku, eylem + puanlar + sayac = 4.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;
use std.textio.all;

entity tb_gn_ll_g2x1024t16_s0 is
  generic (GOLDEN : string := "contract/golden_lunarlander_G-2x1024_k16_tau16_s0.txt");
end entity;

architecture sim of tb_gn_ll_g2x1024t16_s0 is
  constant AW : integer := 5;
  constant W  : integer := 4;
  constant A  : integer := 4;
  signal clk    : std_logic := '0';
  signal resetn : std_logic := '0';
  signal awaddr, araddr : std_logic_vector(AW-1 downto 0) := (others => '0');
  signal awvalid, awready, wvalid, wready, bvalid, bready : std_logic := '0';
  signal arvalid, arready, rvalid, rready : std_logic := '0';
  signal wdata, rdata : std_logic_vector(31 downto 0) := (others => '0');
  signal wstrb : std_logic_vector(3 downto 0) := (others => '1');
  signal bresp, rresp : std_logic_vector(1 downto 0);
  signal done : boolean := false;
begin
  clk <= not clk after 5 ns when not done;

  dut : entity work.axi_gn_ll_g2x1024t16_s0
    generic map (C_S_AXI_ADDR_WIDTH => AW)
    port map (
      s_axi_aclk => clk, s_axi_aresetn => resetn,
      s_axi_awaddr => awaddr, s_axi_awprot => "000", s_axi_awvalid => awvalid, s_axi_awready => awready,
      s_axi_wdata => wdata, s_axi_wstrb => wstrb, s_axi_wvalid => wvalid, s_axi_wready => wready,
      s_axi_bresp => bresp, s_axi_bvalid => bvalid, s_axi_bready => bready,
      s_axi_araddr => araddr, s_axi_arprot => "000", s_axi_arvalid => arvalid, s_axi_arready => arready,
      s_axi_rdata => rdata, s_axi_rresp => rresp, s_axi_rvalid => rvalid, s_axi_rready => rready);

  stim : process
    file f : text;
    variable ln : line;
    variable c : character;
    variable ok : boolean;
    variable words : std_logic_vector(32*W-1 downto 0);
    variable want_s : integer_vector(0 to 3) := (others => 0);
    variable want_a, n, bad, polls : integer := 0;
    variable r : std_logic_vector(31 downto 0);

    procedure axi_write(addr : integer; data : std_logic_vector(31 downto 0); mode : integer) is
      variable aw_done, w_done : boolean := false;
      variable k : integer := 0;
    begin
      wait until rising_edge(clk);
      awaddr <= std_logic_vector(to_unsigned(addr, AW));
      wdata  <= data; bready <= '1';
      if mode /= 1 then awvalid <= '1'; end if;
      if mode /= 2 then wvalid  <= '1'; end if;
      loop
        wait until rising_edge(clk);
        k := k + 1;
        if awvalid = '1' and awready = '1' then aw_done := true; awvalid <= '0'; end if;
        if wvalid  = '1' and wready  = '1' then w_done  := true; wvalid  <= '0'; end if;
        if k = 2 and mode = 1 then awvalid <= '1'; end if;
        if k = 2 and mode = 2 then wvalid  <= '1'; end if;
        exit when bvalid = '1';
        assert k < 50 report "write: timeout" severity failure;
      end loop;
      bready <= '0';
    end procedure;

    procedure axi_read(addr : integer; data : out std_logic_vector(31 downto 0)) is
    begin
      wait until rising_edge(clk);
      araddr <= std_logic_vector(to_unsigned(addr, AW));
      arvalid <= '1'; rready <= '1';
      loop
        wait until rising_edge(clk);
        if arready = '1' then arvalid <= '0'; end if;
        exit when rvalid = '1';
      end loop;
      data := rdata;
      rready <= '0';
    end procedure;

    procedure skip_bar(l : inout line) is
      variable ch : character;
    begin
      loop
        read(l, ch);
        exit when ch = '|';
      end loop;
    end procedure;
  begin
    resetn <= '0';
    for i in 0 to 4 loop wait until rising_edge(clk); end loop;
    resetn <= '1';
    file_open(f, GOLDEN, read_mode);
    while not endfile(f) loop
      readline(f, ln);
      next when ln'length = 0;
      if ln(1) = '#' then next; end if;
      for i in 0 to W - 1 loop
        hread(ln, words(32*i+31 downto 32*i));
      end loop;
      skip_bar(ln);
      for k in 0 to A - 1 loop read(ln, want_s(k)); end loop;
      skip_bar(ln);
      read(ln, want_a);
      for i in 0 to W - 1 loop
        axi_write(4*i, words(32*i+31 downto 32*i), (n + i) mod 3);
      end loop;
      polls := 0;
      loop
        axi_read(16, r);
        polls := polls + 1;
        exit when r(31) = '1';
        assert polls < 100 report "gecerli gelmedi" severity failure;
      end loop;
      ok := to_integer(unsigned(r(1 downto 0))) = want_a;
      axi_read(24, r);
      ok := ok and to_integer(unsigned(r(15 downto 0))) = want_s(0) and to_integer(unsigned(r(31 downto 16))) = want_s(1);
      axi_read(28, r);
      ok := ok and to_integer(unsigned(r(15 downto 0))) = want_s(2);
      ok := ok and to_integer(unsigned(r(31 downto 16))) = want_s(3);
      axi_read(20, r);
      ok := ok and to_integer(unsigned(r)) = 4;
      if not ok then
        bad := bad + 1;
        if bad <= 5 then report "HATA satir " & integer'image(n + 1) severity warning; end if;
      end if;
      n := n + 1;
    end loop;
    file_close(f);
    report "TB ll_g2x1024t16_s0: " & integer'image(n) & " vektor, " & integer'image(bad) & " hata";
    if bad = 0 and n > 0 then report "TB: GECTI"; else report "TB: KALDI" severity failure; end if;
    done <= true;
    wait;
  end process;
end architecture;
