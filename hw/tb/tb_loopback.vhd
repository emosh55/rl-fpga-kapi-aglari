-- Testbench for axi_loopback (hw/ip/loopback/axi_loopback.vhd).
-- Run with GHDL:  ghdl -a --std=08 ../ip/loopback/axi_loopback.vhd tb_loopback.vhd
--                 ghdl -e --std=08 tb_loopback
--                 ghdl -r --std=08 tb_loopback -gW=2   (and -gW=3)
-- or in Vivado xsim (hw/sim_loopback.tcl). Ends with "TB: GECTI" or a failure.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity tb_loopback is
  generic (W : integer := 2);
end entity;

architecture sim of tb_loopback is
  constant AW : integer := 5;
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
  clk <= not clk after 5 ns when not done;   -- 100 MHz like FCLK0

  dut : entity work.axi_loopback
    generic map (W => W, C_S_AXI_ADDR_WIDTH => AW)
    port map (
      s_axi_aclk => clk, s_axi_aresetn => resetn,
      s_axi_awaddr => awaddr, s_axi_awprot => "000", s_axi_awvalid => awvalid, s_axi_awready => awready,
      s_axi_wdata => wdata, s_axi_wstrb => wstrb, s_axi_wvalid => wvalid, s_axi_wready => wready,
      s_axi_bresp => bresp, s_axi_bvalid => bvalid, s_axi_bready => bready,
      s_axi_araddr => araddr, s_axi_arprot => "000", s_axi_arvalid => arvalid, s_axi_arready => arready,
      s_axi_rdata => rdata, s_axi_rresp => rresp, s_axi_rvalid => rvalid, s_axi_rready => rready);

  stim : process
    variable errors : integer := 0;

    -- mode 0: address and data together, 1: data first, 2: address first
    procedure axi_write(addr : integer; data : std_logic_vector(31 downto 0);
                        mode : integer := 0; strb : std_logic_vector(3 downto 0) := "1111") is
      variable aw_done, w_done : boolean := false;
      variable n : integer := 0;
    begin
      wait until rising_edge(clk);
      awaddr <= std_logic_vector(to_unsigned(addr, AW));
      wdata  <= data; wstrb <= strb; bready <= '1';
      if mode /= 1 then awvalid <= '1'; end if;   -- mode 1: address 2 cycles late
      if mode /= 2 then wvalid  <= '1'; end if;   -- mode 2: data 2 cycles late
      loop
        wait until rising_edge(clk);
        n := n + 1;
        if awvalid = '1' and awready = '1' then aw_done := true; awvalid <= '0'; end if;
        if wvalid  = '1' and wready  = '1' then w_done  := true; wvalid  <= '0'; end if;
        if n = 2 and mode = 1 then awvalid <= '1'; end if;
        if n = 2 and mode = 2 then wvalid  <= '1'; end if;
        exit when bvalid = '1';
        assert n < 50 report "write: timeout" severity failure;
      end loop;
      assert aw_done and w_done report "write: B before AW/W handshake" severity failure;
      assert bresp = "00" report "write: bresp not OKAY" severity failure;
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
      assert rresp = "00" report "read: rresp not OKAY" severity failure;
      rready <= '0';
    end procedure;

    procedure check(got, exp : std_logic_vector(31 downto 0); what : string) is
    begin
      if got /= exp then
        report what & ": got " & to_hstring(got) & " expected " & to_hstring(exp) severity error;
        errors := errors + 1;
      end if;
    end procedure;

    variable d, v : std_logic_vector(31 downto 0);
    type pat_t is array (0 to 3) of std_logic_vector(31 downto 0);
    variable pat : pat_t;
    variable seed : unsigned(31 downto 0) := x"1234ABCD";
  begin
    wait for 50 ns;
    resetn <= '1';
    wait for 20 ns;

    -- 1. After reset: everything reads 0
    for i in 0 to 7 loop
      axi_read(4*i, d); check(d, x"00000000", "reset reg " & integer'image(i));
    end loop;

    -- 2. 200 rounds of random words, write modes rotated
    for r in 0 to 199 loop
      for i in 0 to W-1 loop
        seed := seed(30 downto 0) & (seed(31) xor seed(21) xor seed(1) xor seed(0));  -- LFSR
        pat(i) := std_logic_vector(seed);
      end loop;
      for i in 0 to W-1 loop
        axi_write(4*i, pat(i), r mod 3);
        if i < W-1 then   -- before the last word valid must be 0
          axi_read(16, v);
          if v(31) /= '0' then
            report "valid set before last word, round " & integer'image(r) severity error;
            errors := errors + 1;
          end if;
        end if;
      end loop;
      axi_read(16, v);
      check(v, '1' & (30 downto 2 => '0') & pat(0)(1 downto 0), "output round " & integer'image(r));
      axi_read(20, d);
      check(d, x"00000001", "cycle counter round " & integer'image(r));
      for i in 0 to W-1 loop
        axi_read(4*i, d); check(d, pat(i), "readback word " & integer'image(i));
      end loop;
    end loop;

    -- 3. Writing word 0 clears valid (when W > 1)
    if W > 1 then
      axi_write(0, x"00000002");
      axi_read(16, v);
      if v(31) /= '0' then report "valid not cleared" severity error; errors := errors + 1; end if;
    end if;

    -- 4. Byte strobe: only byte 2 of word 0
    axi_write(0, x"FFFFFFFF", 0, "1111");
    axi_write(0, x"00AB0000", 0, "0100");
    axi_read(0, d); check(d, x"FFABFFFF", "wstrb byte 2");

    -- 5. Words beyond W and registers 6,7 read 0; writes to output/counter ignored
    for i in W to 3 loop
      axi_write(4*i, x"DEADBEEF"); axi_read(4*i, d); check(d, x"00000000", "unused word " & integer'image(i));
    end loop;
    axi_read(16, v);
    axi_write(16, x"00000000"); axi_read(16, d); check(d, v, "write to output ignored");
    axi_read(28, d); check(d, x"00000000", "reg 7");

    if errors = 0 then
      report "TB: GECTI (W=" & integer'image(W) & ")" severity note;
    else
      report "TB: KALDI, " & integer'image(errors) & " hata" severity failure;
    end if;
    done <= true;
    wait;
  end process;
end architecture;
