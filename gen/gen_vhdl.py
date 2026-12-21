"""VHDL uretici (sozlesme v1): data/nets/<gorev>_<net_id>.json -> hw/ip/gatenet/axi_gn_<etiket>.vhd (+ testbench)
Uretilen IP loopback ile ayni kayit haritasini ve el sikismayi kullanir (sozlesme madde 7):
  0x00..4*(W-1) giris kelimeleri | 0x10 cikis (bit 31 gecerli, 1:0 eylem) | 0x14 PL cevrim sayaci
  0x18 puan0 (15:0) | puan1 (31:16)  | 0x1C puan2 (15:0) | puan3 (31:16)   <- hata ayiklama icin ek (taslak)
Boru hatti (100 MHz'te zamanlama icin): son kelime yazilir (E0) -> kapi katmanlari kombinasyonel, E1'de kayda
-> E2'de 32'lik parca toplamlari kayda -> E3'te grup toplamlari kayda -> E4'te eylem, gecerli = 1. PL sayaci 4. Kullanim: python gen/gen_vhdl.py data/nets/<dosya>.json [...]"""
import os, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ref

OUT = "hw/ip/gatenet"
VG = {0: "'0'", 1: "{a} and {b}", 2: "{a} and not {b}", 3: "{a}", 4: "not {a} and {b}", 5: "{b}",
      6: "{a} xor {b}", 7: "{a} or {b}", 8: "not ({a} or {b})", 9: "not ({a} xor {b})", 10: "not {b}",
      11: "{a} or not {b}", 12: "not {a}", 13: "not {a} or {b}", 14: "not ({a} and {b})", 15: "'1'"}


def tag_of(net):
    t = {"CartPole-v1": "cp", "Acrobot-v1": "ac", "LunarLander-v3": "ll"}[net["task"]]
    nid = net["net_id"]  # G-2x128_k16_tau8_s0 / R-2x16_k16_s0
    kind, rest = nid.split("-", 1)
    parts = rest.split("_")
    size, seed = parts[0], parts[-1]
    # tau etikete girer (ayni boyut ve tohumda farkli tau'lu aglar ayni dosyaya yazilmasin). M2'deki 4 IP bu kuraldan
    # once uretildi: hw/ip/gatenet/axi_gn_cp_g2x128_s0.vhd gibi eski adlarla repoda kayitli kalir.
    tau = next((x[3:].replace(".", "p") for x in parts if x.startswith("tau")), "")
    return f"{t}_{kind.lower()}{size}" + (f"t{tau}" if tau else "") + f"_{seed}"


def commit():
    try:
        return subprocess.check_output(["git", "rev-parse", "--short", "HEAD"], text=True).strip()
    except Exception:
        return "?"


def sum_tree(prefix, items, lines, decls):
    """items: [(unsigned ifade, genislik)]. Dengeli toplama agaci; (sonuc ifadesi, genislik) dondurur."""
    level = list(items)
    lvl = 0
    while len(level) > 1:
        nxt = []
        for i in range(0, len(level) - 1, 2):
            (a, wa), (b, wb) = level[i], level[i + 1]
            w = max(wa, wb) + 1
            name = f"{prefix}_{lvl}_{i // 2}"
            decls.append(f"  signal {name} : unsigned({w - 1} downto 0);")
            lines.append(f"  {name} <= resize({a}, {w}) + resize({b}, {w});")
            nxt.append((name, w))
        if len(level) % 2:
            nxt.append(level[-1])
        level = nxt
        lvl += 1
    return level[0]


CHUNK = 32  # 1. toplama kademesi: 32 bitlik parcalar (100 MHz'te 2x1024 icin gerekli, 20.11 zamanlama)


def generate(net):
    tag = tag_of(net)
    D, K = net["encoding"]["obs_dim"], net["encoding"]["thresholds_per_dim"]
    B, W, A = D * K, ref.n_words(net), net["output"]["num_actions"]
    gs = net["output"]["group_size"]
    L = net["_L"]
    decls, body = [], []
    # giris bitleri: x(i) = inw(i/32)(i%32)
    decls.append(f"  signal x : std_logic_vector({B - 1} downto 0);")
    for w in range(W):
        lo, hi = 32 * w, min(32 * w + 31, B - 1)
        body.append(f"  x({hi} downto {lo}) <= inw({w})({hi - lo} downto 0);")
    prev = "x"
    for li, g in enumerate(L):
        cur = f"l{li + 1}"
        decls.append(f"  signal {cur} : std_logic_vector({len(g) - 1} downto 0);")
        for j, (t, a, b) in enumerate(g):
            body.append(f"  {cur}({j}) <= {VG[int(t)].format(a=f'{prev}({a})', b=f'{prev}({b})')};")
        prev = cur
    last = len(L[-1])
    decls.append(f"  signal g_q : std_logic_vector({last - 1} downto 0) := (others => '0');")
    body.append("  -- grup toplamlari, iki kademe: E2'de 32'lik parca toplamlari, E3'te parcalarin toplami")
    sums, chunk_regs = [], []
    for k in range(A):
        parts = []
        idx = list(range(k * gs, (k + 1) * gs))
        for c in range(0, gs, CHUNK):
            bits = idx[c:c + CHUNK]
            ex, w = sum_tree(f"pc{k}_{c // CHUNK}", [(f"unsigned'(0 => g_q({j}))", 1) for j in bits], body, decls)
            reg = f"cq{k}_{c // CHUNK}"
            decls.append(f"  signal {reg} : unsigned({w - 1} downto 0) := (others => '0');")
            chunk_regs.append(f"      {reg} <= {ex};" if not ex.startswith("unsigned'") else f"      {reg} <= {ex};")
            parts.append((reg, w))
        sums.append(sum_tree(f"ps{k}", parts, body, decls))
    decls.append(f"  type score_arr is array (0 to {A - 1}) of unsigned(15 downto 0);")
    decls.append("  signal s_q : score_arr := (others => (others => '0'));")
    s_assign = "\n".join(f"        s_q({k}) <= resize({n}, 16);" for k, (n, _) in enumerate(sums))
    # 0x1C: puan2 (15:0) | puan3 (31:16). Eylem sayisina gore Python'da uretilir (olu dalda sinir disi indeks olmasin).
    assert 2 <= A <= 4, "sozlesme en fazla 4 eylem (cikis bit 1:0)"
    sreg1_line = {2: "sreg1 <= (others => '0');",
                  3: 'sreg1 <= x"0000" & std_logic_vector(s_q(2));',
                  4: "sreg1 <= std_logic_vector(s_q(3)) & std_logic_vector(s_q(2));"}[A]
    s2_check = "" if A == 2 else (
        "      axi_read(28, r);\n"
        "      ok := ok and to_integer(unsigned(r(15 downto 0))) = want_s(2);\n"
        + ("      ok := ok and to_integer(unsigned(r(31 downto 16))) = want_s(3);\n" if A == 4 else
           "      ok := ok and to_integer(unsigned(r(31 downto 16))) = 0;\n"))
    vhdl = SHELL.format(tag=tag, W=W, A=A, B=B, task=net["task"], net_id=net["net_id"], commit=commit(),
                        widths=[len(l) for l in L], decls="\n".join(decls), body="\n".join(body),
                        s_assign=s_assign, last=last, lastsig=prev, chunk_assign="\n".join(chunk_regs),
                        sreg1_line=sreg1_line)
    tb = TB.format(tag=tag, W=W, A=A, golden=f"golden_{ref.NAMES[net['task']]}_{net['net_id']}.txt",
                   s2_check=s2_check.rstrip("\n"))
    return tag, vhdl, tb


SHELL = """-- Otomatik uretildi: gen/gen_vhdl.py (commit {commit}). Elle degistirmeyin.
-- Ag: {task} {net_id}, giris {B} bit = {W} kelime, katmanlar {widths}, eylem {A}.
-- Kayit haritasi ve el sikisma: contract/README.md madde 7 (loopback IP ile ayni) + 0x18/0x1C puanlar.
-- Gecerli biti son kelime yazildiktan 4 cevrim sonra 1 olur; PL sayaci 4 gosterir.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity axi_gn_{tag} is
  generic (C_S_AXI_ADDR_WIDTH : integer := 5);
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

architecture rtl of axi_gn_{tag} is
  constant W : integer := {W};
  constant A : integer := {A};
  type word_array is array (0 to 3) of std_logic_vector(31 downto 0);
  signal inw      : word_array := (others => (others => '0'));
  signal outreg   : std_logic_vector(31 downto 0) := (others => '0');
  signal cnt      : unsigned(31 downto 0) := (others => '0');
  signal running, p1, p2, p3 : std_logic := '0';
  signal sreg0, sreg1 : std_logic_vector(31 downto 0) := (others => '0');

  signal awready, wready, bvalid, arready, rvalid : std_logic := '0';
  signal aw_hold  : std_logic := '0';
  signal w_hold   : std_logic := '0';
  signal awaddr_q : std_logic_vector(C_S_AXI_ADDR_WIDTH-1 downto 0) := (others => '0');
  signal wdata_q  : std_logic_vector(31 downto 0) := (others => '0');
  signal wstrb_q  : std_logic_vector(3 downto 0) := (others => '0');
  signal rdata    : std_logic_vector(31 downto 0) := (others => '0');

  -- kapi agi
{decls}
begin
  s_axi_awready <= awready;
  s_axi_wready  <= wready;
  s_axi_bvalid  <= bvalid;
  s_axi_bresp   <= "00";
  s_axi_arready <= arready;
  s_axi_rvalid  <= rvalid;
  s_axi_rresp   <= "00";
  s_axi_rdata   <= rdata;

  -- kapi katmanlari (kombinasyonel, giris kayitlarindan)
{body}

  -- boru hatti: E1 g_q, E2 parca toplamlari, E3 s_q, E4 eylem
  process (s_axi_aclk)
  begin
    if rising_edge(s_axi_aclk) then
      g_q <= {lastsig};
{chunk_assign}
{s_assign}
    end if;
  end process;

  -- Yazma kanali + boru hatti kontrolu (loopback ile ayni el sikisma)
  process (s_axi_aclk)
    variable idx  : integer;
    variable word : std_logic_vector(31 downto 0);
    variable best : integer range 0 to 3;
  begin
    if rising_edge(s_axi_aclk) then
      if s_axi_aresetn = '0' then
        awready <= '0'; wready <= '0'; bvalid <= '0';
        aw_hold <= '0'; w_hold <= '0';
        inw <= (others => (others => '0'));
        outreg <= (others => '0'); cnt <= (others => '0');
        running <= '0'; p1 <= '0'; p2 <= '0'; p3 <= '0';
      else
        awready <= '0';
        wready  <= '0';

        p1 <= running;
        p2 <= p1;
        p3 <= p2;
        running <= '0';
        if running = '1' or p1 = '1' or p2 = '1' or p3 = '1' then
          cnt <= cnt + 1;
        end if;
        if p3 = '1' then  -- E4: s_q hazir
          best := 0;
          for k in 1 to A - 1 loop
            if s_q(k) > s_q(best) then best := k; end if;   -- esitlikte en kucuk indeks
          end loop;
          outreg <= (others => '0');
          outreg(31) <= '1';
          outreg(1 downto 0) <= std_logic_vector(to_unsigned(best, 2));
          sreg0 <= std_logic_vector(s_q(1)) & std_logic_vector(s_q(0));
          {sreg1_line}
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
            outreg(31) <= '0';               -- yeni giris gecerliyi siler
            if idx = W - 1 then              -- son kelime hesabi baslatir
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
            when 0 to 3 =>
              if idx < W then rdata <= inw(idx); else rdata <= (others => '0'); end if;
            when 4      => rdata <= outreg;
            when 5      => rdata <= std_logic_vector(cnt);
            when 6      => rdata <= sreg0;
            when 7      => rdata <= sreg1;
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
"""


TB = """-- Otomatik uretildi: gen/gen_vhdl.py. axi_gn_{tag} icin altin vektor testbench'i.
-- GHDL: ghdl -a --std=08 axi_gn_{tag}.vhd tb_gn_{tag}.vhd && ghdl -r --std=08 tb_gn_{tag} -gGOLDEN=<yol>/{golden}
-- Her satir: W kelime yaz (farkli AW/W siralari), 0x10'u gecerli olana kadar oku, eylem + puanlar + sayac = 4.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;
use std.textio.all;

entity tb_gn_{tag} is
  generic (GOLDEN : string := "contract/{golden}");
end entity;

architecture sim of tb_gn_{tag} is
  constant AW : integer := 5;
  constant W  : integer := {W};
  constant A  : integer := {A};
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

  dut : entity work.axi_gn_{tag}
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
{s2_check}
      axi_read(20, r);
      ok := ok and to_integer(unsigned(r)) = 4;
      if not ok then
        bad := bad + 1;
        if bad <= 5 then report "HATA satir " & integer'image(n + 1) severity warning; end if;
      end if;
      n := n + 1;
    end loop;
    file_close(f);
    report "TB {tag}: " & integer'image(n) & " vektor, " & integer'image(bad) & " hata";
    if bad = 0 and n > 0 then report "TB: GECTI"; else report "TB: KALDI" severity failure; end if;
    done <= true;
    wait;
  end process;
end architecture;
"""


def main():
    os.makedirs(OUT, exist_ok=True)
    for path in sys.argv[1:]:
        net = ref.load_net(path)
        tag, vhdl, tb = generate(net)
        open(f"{OUT}/axi_gn_{tag}.vhd", "w").write(vhdl)
        os.makedirs("hw/tb", exist_ok=True)
        open(f"hw/tb/tb_gn_{tag}.vhd", "w").write(tb)
        print(f"{OUT}/axi_gn_{tag}.vhd  hw/tb/tb_gn_{tag}.vhd")


if __name__ == "__main__":
    main()
