-- Otomatik uretildi: gen/gen_dongu.py. axi_dongu_cp_g2x128t8_s0 icin bolum testbench'i.
-- Her satir: baslangic durumu yaz, baslat, bitene kadar oku; adim, dustu, son durum, cevrim, eylem gunlugu Python'la ayni mi.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;
use std.textio.all;

entity tb_dongu_cp_g2x128t8_s0 is
  generic (BEKLENEN : string := "hw/tb/dongu_cp_g2x128t8_s0.txt");
end entity;

architecture sim of tb_dongu_cp_g2x128t8_s0 is
  constant AW : integer := 7;
  signal clk    : std_logic := '0';
  signal resetn : std_logic := '0';
  signal awaddr, araddr : std_logic_vector(AW-1 downto 0) := (others => '0');
  signal awvalid, awready, wvalid, wready, bvalid, bready : std_logic := '0';
  signal arvalid, arready, rvalid, rready : std_logic := '0';
  signal wdata, rdata : std_logic_vector(31 downto 0) := (others => '0');
  signal bresp, rresp : std_logic_vector(1 downto 0);
  signal done : boolean := false;
begin
  clk <= not clk after 5 ns when not done;

  dut : entity work.axi_dongu_cp_g2x128t8_s0
    generic map (C_S_AXI_ADDR_WIDTH => AW)
    port map (
      s_axi_aclk => clk, s_axi_aresetn => resetn,
      s_axi_awaddr => awaddr, s_axi_awprot => "000", s_axi_awvalid => awvalid, s_axi_awready => awready,
      s_axi_wdata => wdata, s_axi_wstrb => "1111", s_axi_wvalid => wvalid, s_axi_wready => wready,
      s_axi_bresp => bresp, s_axi_bvalid => bvalid, s_axi_bready => bready,
      s_axi_araddr => araddr, s_axi_arprot => "000", s_axi_arvalid => arvalid, s_axi_arready => arready,
      s_axi_rdata => rdata, s_axi_rresp => rresp, s_axi_rvalid => rvalid, s_axi_rready => rready);

  stim : process
    file f : text;
    variable ln : line;
    variable ok : boolean;
    variable init, fin : std_logic_vector(127 downto 0);
    variable lg : std_logic_vector(511 downto 0);
    variable steps, fell, cyc, n, bad, polls : integer := 0;
    variable r : std_logic_vector(31 downto 0);

    procedure axi_write(addr : integer; data : std_logic_vector(31 downto 0)) is
      variable k : integer := 0;
    begin
      wait until rising_edge(clk);
      awaddr <= std_logic_vector(to_unsigned(addr, AW));
      wdata <= data; bready <= '1'; awvalid <= '1'; wvalid <= '1';
      loop
        wait until rising_edge(clk);
        k := k + 1;
        if awready = '1' then awvalid <= '0'; end if;
        if wready = '1' then wvalid <= '0'; end if;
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
  begin
    resetn <= '0';
    for i in 0 to 4 loop wait until rising_edge(clk); end loop;
    resetn <= '1';
    axi_read(28, r);
    assert r = x"01050025" report "sabit kayit 0x1C yanlis" severity failure;
    axi_read(4, r);
    assert to_integer(unsigned(r)) = 500 report "en cok adim 500 degil" severity failure;
    file_open(f, BEKLENEN, read_mode);
    while not endfile(f) loop
      readline(f, ln);
      next when ln'length = 0;
      if ln(1) = '#' then next; end if;
      for i in 0 to 3 loop hread(ln, init(32*i+31 downto 32*i)); end loop;
      read(ln, steps); read(ln, fell);
      for i in 0 to 3 loop hread(ln, fin(32*i+31 downto 32*i)); end loop;
      read(ln, cyc);
      for i in 0 to 15 loop hread(ln, lg(32*i+31 downto 32*i)); end loop;
      for i in 0 to 3 loop axi_write(8 + 4*i, init(32*i+31 downto 32*i)); end loop;
      axi_write(0, x"00000001");
      polls := 0;
      loop
        axi_read(0, r);
        polls := polls + 1;
        exit when r(31) = '1' and r(30) = '0';
        assert polls < 200000 report "bolum bitmedi" severity failure;
      end loop;
      ok := to_integer(unsigned(r(9 downto 0))) = steps and (r(29) = '1') = (fell = 1);
      for i in 0 to 3 loop
        axi_read(8 + 4*i, r);
        ok := ok and r = fin(32*i+31 downto 32*i);
      end loop;
      axi_read(24, r);
      ok := ok and to_integer(unsigned(r)) = cyc;
      for i in 0 to 15 loop
        axi_read(64 + 4*i, r);
        ok := ok and r = lg(32*i+31 downto 32*i);
      end loop;
      if not ok then
        bad := bad + 1;
        if bad <= 5 then report "HATA bolum " & integer'image(n) severity warning; end if;
      end if;
      n := n + 1;
    end loop;
    file_close(f);
    report "TB_SONUC dongu_cp_g2x128t8_s0: " & integer'image(n) & " bolum, " & integer'image(bad) & " hata";
    if bad = 0 and n > 0 then report "TB: GECTI"; else report "TB: KALDI" severity failure; end if;
    done <= true;
    wait;
  end process;
end architecture;
