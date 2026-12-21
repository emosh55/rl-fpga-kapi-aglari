-- AXI4-Lite loopback IP (contract/README.md section 7).
-- Same register map and handshake as the gate-net IP, but no computation:
-- one clock after the last input word is written, the output register shows
-- valid = 1 and the low two bits of input word 0. The time the ARM measures
-- through this IP is the pure PS-PL communication floor (H4 calibration).
--
--   0x00 .. 4*(W-1)  input words (read back as written)
--   0x10             output: bit 31 valid, bits 1:0 action (= word0(1:0))
--   0x14             PL cycle counter: cycles from start to valid
--   others           read 0; writes to 0x10 / 0x14 / others are ignored
--
-- Writing any input word clears valid; writing word W-1 starts the "computation".
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity axi_loopback is
  generic (
    W                  : integer range 1 to 4 := 2;  -- input words (CartPole 2, Acrobot 3)
    C_S_AXI_ADDR_WIDTH : integer := 5                -- 8 registers x 4 bytes
  );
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
  -- Tell Vivado's block designer which ports form the AXI4-Lite slave "S_AXI"
  -- and which clock and reset drive it (module reference, no IP packager needed).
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

architecture rtl of axi_loopback is
  type word_array is array (0 to 3) of std_logic_vector(31 downto 0);
  signal inw      : word_array := (others => (others => '0'));
  signal outreg   : std_logic_vector(31 downto 0) := (others => '0');
  signal cnt      : unsigned(31 downto 0) := (others => '0');
  signal running  : std_logic := '0';

  signal awready, wready, bvalid, arready, rvalid : std_logic := '0';
  signal aw_hold  : std_logic := '0';
  signal w_hold   : std_logic := '0';
  signal awaddr_q : std_logic_vector(C_S_AXI_ADDR_WIDTH-1 downto 0) := (others => '0');
  signal wdata_q  : std_logic_vector(31 downto 0) := (others => '0');
  signal wstrb_q  : std_logic_vector(3 downto 0) := (others => '0');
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

  -- Write channel: address and data may arrive in either order; one write at a time.
  process (s_axi_aclk)
    variable idx  : integer;
    variable word : std_logic_vector(31 downto 0);
  begin
    if rising_edge(s_axi_aclk) then
      if s_axi_aresetn = '0' then
        awready <= '0'; wready <= '0'; bvalid <= '0';
        aw_hold <= '0'; w_hold <= '0';
        inw <= (others => (others => '0'));
        outreg <= (others => '0'); cnt <= (others => '0'); running <= '0';
      else
        awready <= '0';
        wready  <= '0';

        -- "computation": loopback finishes one cycle after start
        if running = '1' then
          cnt     <= cnt + 1;
          outreg  <= (others => '0');
          outreg(31)         <= '1';
          outreg(1 downto 0) <= inw(0)(1 downto 0);
          running <= '0';
        end if;

        if aw_hold = '0' and s_axi_awvalid = '1' and awready = '0' and bvalid = '0' then
          awready  <= '1';
          aw_hold  <= '1';
          awaddr_q <= s_axi_awaddr;
        end if;
        if w_hold = '0' and s_axi_wvalid = '1' and wready = '0' and bvalid = '0' then
          wready  <= '1';
          w_hold  <= '1';
          wdata_q <= s_axi_wdata;
          wstrb_q <= s_axi_wstrb;
        end if;

        if aw_hold = '1' and w_hold = '1' and bvalid = '0' then
          idx := to_integer(unsigned(awaddr_q(C_S_AXI_ADDR_WIDTH-1 downto 2)));
          if idx < W then
            word := inw(idx);
            for b in 0 to 3 loop
              if wstrb_q(b) = '1' then
                word(8*b+7 downto 8*b) := wdata_q(8*b+7 downto 8*b);
              end if;
            end loop;
            inw(idx)   <= word;
            outreg(31) <= '0';               -- new input clears valid
            if idx = W - 1 then              -- last word starts the computation
              running <= '1';
              cnt     <= (others => '0');
            end if;
          end if;
          bvalid  <= '1';
          aw_hold <= '0';
          w_hold  <= '0';
        end if;

        if bvalid = '1' and s_axi_bready = '1' then
          bvalid <= '0';
        end if;
      end if;
    end if;
  end process;

  -- Read channel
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
            when 0 to 3 =>
              if idx < W then rdata <= inw(idx); else rdata <= (others => '0'); end if;
            when 4      => rdata <= outreg;
            when 5      => rdata <= std_logic_vector(cnt);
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
