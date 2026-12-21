"""Yonga ustu dongu IP'si: CartPole fizigi + termometre + kapi agi + bolum denetcisi, hepsi PL'de.
ARM yalnizca baslangic durumunu yazar, baslatir ve bolum bitince sonucu okur; adim basina ARM yok.
Fizik tanimi gen/fizik_sabit.py (OPS listesi, Q8.24); bu uretici ayni listeyi cizelgeleyip VHDL'e cevirir.

Kayit haritasi (AXI-Lite, 7 bit adres):
  0x00 Y: bit 0 = 1 bolumu baslat (mesgulken yok sayilir)
       O: bit 31 bitti, bit 30 mesgul, bit 29 dustu (0 = 500'e ulasti/kesildi), bit 9:0 adim sayisi (= odul)
  0x04 Y/O: en cok adim (sifirlamada 500)
  0x08 0x0C 0x10 0x14 Y: baslangic x, xd, th, thd (Q8.24, isaretli)  O: guncel durum (bolum bitince son durum)
  0x18 O: bolum boyunca gecen PL cevrimi (100 MHz)
  0x1C O: sabit: bit 15:0 adim basina cevrim, 23:16 karar gecikmesi (cevrim), 31:24 surum
  0x40..0x7C O: eylem gunlugu, 512 bit (adim i'nin eylemi = kelime i/32, bit i%32)
Bir adim: ph = 0'da durum hazir. Karar boru hatti (termometre -> kapi katmanlari -> parca toplamlari -> grup toplamlari
-> eylem) ph = 0..4, eylem ph = 5'ten itibaren kullanilabilir. Fizik eylemden bagimsiz islemlere ph = 0'da baslar
(karar ve fizik ortusur); eyleme bagli tek islem temp'tir. Carpma birimleri boru hatli (gecikme LAT, her cevrim yeni is).
Kullanim: python gen/gen_dongu.py data/nets/cartpole_G-2x32_k16_tau3_s0.json [...]  (+ --test: GHDL, 120 bolum)"""
import os, subprocess, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ref, fizik_sabit as fs
from gen_vhdl import VG, sum_tree, CHUNK, commit, tag_of

OUT = "hw/ip/dongu"
TBD = "hw/tb"
LAT = 4      # carpma: giris kaydi -> carpim kaydi -> ikinci kayit -> yuvarla + topla hedefe; hedef LAT sonra okunur
UNITS = 4    # carpma birimi sayisi (32x32 = 4 DSP48E1 her biri)
DEC = 5      # karar gecikmesi: eylem ph = DEC'den itibaren hazir
VERSION = 1


def schedule():
    """Liste cizelgeleme. Donus: islem basina (baslangic, birim), hazir zamanlari, PH_END (taahhut cevrimi)."""
    ready = {k: 0 for k in fs.STATE}
    ready["$F_A"] = DEC
    use = {}
    out = []
    for dst, a, b, ek, neg in fs.OPS:
        srcs = [a] + ([b] if b and not b.startswith("#") else []) + ([ek] if ek and (not ek.startswith("$") or ek == "$F_A") else [])
        t = max(ready[s] for s in srcs)
        if b is None:   # carpmasiz: tek cevrim
            out.append((t, None))
            ready[dst] = t + 1
            continue
        while use.get(t, 0) >= UNITS:
            t += 1
        u = use.get(t, 0)
        use[t] = u + 1
        out.append((t, u))
        ready[dst] = t + LAT
    ph_end = max(ready[k] for k in fs.NEXT)
    return out, ready, ph_end


def sgn(v, w=32):
    assert -(1 << (w - 1)) <= v < (1 << (w - 1)), v
    return f'to_signed({v}, {w})' if -(1 << 31) < v < (1 << 31) else f'signed\'(x"{v & ((1 << w) - 1):0{w // 4}X}")'


def generate(net):
    assert net["task"] == "CartPole-v1"
    tag = "cp_" + tag_of(net)[3:]
    D, K = net["encoding"]["obs_dim"], net["encoding"]["thresholds_per_dim"]
    B, A, gs = D * K, net["output"]["num_actions"], net["output"]["group_size"]
    assert D == 4 and A == 2
    TQ = fs.thr_q(net)
    sch, ready, ph_end = schedule()
    regs = sorted({o[0] for o in fs.OPS})
    decls, body = [], []

    # --- karar: termometre (sabit karsilastiricilar), kapi katmanlari, toplamlar
    st = {d: n for d, n in enumerate(fs.STATE)}
    therm = []
    for d in range(D):
        for j in range(K):
            therm.append(f"      bits_q({d * K + j}) <= b2l(s_{st[d]} > {sgn(TQ[d][j])});")
    prev = "bits_q"
    for li, g in enumerate(net["_L"]):
        cur = f"l{li + 1}"
        decls.append(f"  signal {cur} : std_logic_vector({len(g) - 1} downto 0);")
        for j, (t, a, b) in enumerate(g):
            body.append(f"  {cur}({j}) <= {VG[int(t)].format(a=f'{prev}({a})', b=f'{prev}({b})')};")
        prev = cur
    last = len(net["_L"][-1])
    decls.append(f"  signal g_q : std_logic_vector({last - 1} downto 0) := (others => '0');")
    sums, chunk_regs = [], []
    for k in range(A):
        parts = []
        idx = list(range(k * gs, (k + 1) * gs))
        for c in range(0, gs, CHUNK):
            ex, w = sum_tree(f"pc{k}_{c // CHUNK}", [(f"unsigned'(0 => g_q({j}))", 1) for j in idx[c:c + CHUNK]], body, decls)
            reg = f"cq{k}_{c // CHUNK}"
            decls.append(f"  signal {reg} : unsigned({w - 1} downto 0) := (others => '0');")
            chunk_regs.append(f"      {reg} <= {ex};")
            parts.append((reg, w))
        sums.append(sum_tree(f"ps{k}", parts, body, decls))
    s_assign = "\n".join(f"      s_q({k}) <= resize({n}, 16);" for k, (n, _) in enumerate(sums))

    # --- fizik: carpma birimi girisleri ve hedef yakalamalari, ph'ye gore
    issue = {}   # t -> satirlar
    capt = {}    # t -> satirlar
    for (dst, a, b, ek, neg), (t, u) in zip(fs.OPS, sch):
        if ek is None:
            e = None
        elif ek == "$F_A":
            e = "fa"
        elif ek.startswith("$"):
            e = sgn(fs.c_q24(ek[1:]))
        else:
            e = f"r_{ek}" if ek not in fs.STATE else f"s_{ek}"
        src = lambda n: f"s_{n}" if n in fs.STATE else f"r_{n}"
        if b is None:
            capt.setdefault(t, []).append(f"          r_{dst} <= {e} - {src(a)};")
            continue
        if b.startswith("#"):
            bb, f = sgn(fs.CQ[b[1:]]), fs.FC[b[1:]]
        else:
            bb, f = src(b), fs.F
        issue.setdefault(t, []).append(f"          ua({u}) <= {src(a)}; ub({u}) <= {bb};")
        rp = f"yuv(um{LAT - 3}({u}), {f})"
        rhs = rp if e is None else (f"{e} - {rp}" if neg else f"{e} + {rp}")
        capt.setdefault(t + LAT - 1, []).append(f"          r_{dst} <= {rhs};")
    case_lines = []
    for t in sorted(set(issue) | set(capt)):
        case_lines.append(f"        when {t} =>")
        case_lines += issue.get(t, []) + capt.get(t, [])
    pipe = "\n".join(f"      um{i} <= um{i - 1};" for i in range(1, LAT - 2))
    word_cyc = ph_end + 1
    const1c = (VERSION << 24) | (DEC << 16) | word_cyc
    vhdl = SHELL.format(
        tag=tag, task=net["task"], net_id=net["net_id"], commit=commit(), B=B, last=last, lastsig=prev,
        widths=[len(l) for l in net["_L"]], decls="\n".join(decls), body="\n".join(body), therm="\n".join(therm),
        chunk_assign="\n".join(chunk_regs), s_assign=s_assign, regs=", ".join(f"r_{r}" for r in regs),
        units=UNITS, lat=LAT, dec=DEC, ph_end=ph_end, cases="\n".join(case_lines), pipe=pipe,
        um_decl="\n".join(f"  signal um{i} : prod_arr := (others => (others => '0'));" for i in range(1, LAT - 2)),
        ftm=sgn(fs.F_TM), xlim=fs.X_LIM, thlim=fs.TH_LIM, const1c=f'x"{const1c:08X}"',
        nx="r_nx", nxd="r_nxd", nth="r_nth", nthd="r_nthd", word_cyc=word_cyc)
    return tag, vhdl, word_cyc, ph_end, sch


SHELL = """-- Otomatik uretildi: gen/gen_dongu.py (commit {commit}). Elle degistirmeyin.
-- Yonga ustu dongu: CartPole fizigi (gen/fizik_sabit.py, Q8.24) + termometre + kapi agi ({task} {net_id},
-- giris {B} bit, katmanlar {widths}) + bolum denetcisi. Kayit haritasi gen/gen_dongu.py basinda.
-- Adim {word_cyc} cevrim (ph 0..{ph_end}), karar gecikmesi {dec} cevrim, {units} carpma birimi, carpma gecikmesi {lat}.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity axi_dongu_{tag} is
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

architecture rtl of axi_dongu_{tag} is
  type sarr is array (natural range <>) of signed(31 downto 0);
  type prod_arr is array (0 to {units} - 1) of signed(63 downto 0);
  type in_arr is array (0 to {units} - 1) of signed(31 downto 0);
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
  signal {regs} : signed(31 downto 0) := (others => '0');
  signal fa : signed(31 downto 0) := (others => '0');
  -- carpma birimleri
  signal ua, ub : in_arr := (others => (others => '0'));
  signal um0 : prod_arr := (others => (others => '0'));
{um_decl}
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
  signal bits_q : std_logic_vector({B} - 1 downto 0) := (others => '0');
  signal s_q : score_arr := (others => (others => '0'));
{decls}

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
{body}

  -- karar boru hatti, serbest kosar: ph0 sonunda bits_q, ph1 g_q, ph2 parca toplamlari, ph3 s_q, ph4 sonunda eylem
  process (s_axi_aclk)
  begin
    if rising_edge(s_axi_aclk) then
{therm}
      g_q <= {lastsig};
{chunk_assign}
{s_assign}
    end if;
  end process;

  -- carpma birimleri: ua/ub (ph t) -> um0 (t+1) -> ... -> hedef yakalama (t+{lat}-1), hedef t+{lat}'te okunur
  process (s_axi_aclk)
  begin
    if rising_edge(s_axi_aclk) then
      for u in 0 to {units} - 1 loop
        um0(u) <= ua(u) * ub(u);
      end loop;
{pipe}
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
          if ph = {dec} - 1 then              -- eylem: s_q ph3 sonunda hazir, ph4'te karsilastir
            if s_q(1) > s_q(0) then           -- esitlikte en kucuk indeks (0)
              act <= '1'; fa <= {ftm}; alog(to_integer(nstep)) <= '1';
            else
              act <= '0'; fa <= -{ftm}; alog(to_integer(nstep)) <= '0';
            end if;
          end if;
          case ph is
{cases}
            when others => null;
          end case;
          if ph = {ph_end} then               -- taahhut: yeni durum, dusme denetimi
            s_x <= {nx}; s_xd <= {nxd}; s_th <= {nth}; s_thd <= {nthd};
            nstep <= nstep + 1;
            dus := {nx} > to_signed({xlim}, 32) or {nx} < to_signed(-{xlim}, 32) or
                     {nth} > to_signed({thlim}, 32) or {nth} < to_signed(-{thlim}, 32);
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
            when 7 => rdata <= {const1c};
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
"""


TB = """-- Otomatik uretildi: gen/gen_dongu.py. axi_dongu_{tag} icin bolum testbench'i.
-- Her satir: baslangic durumu yaz, baslat, bitene kadar oku; adim, dustu, son durum, cevrim, eylem gunlugu Python'la ayni mi.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;
use std.textio.all;

entity tb_dongu_{tag} is
  generic (BEKLENEN : string := "hw/tb/dongu_{tag}.txt");
end entity;

architecture sim of tb_dongu_{tag} is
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

  dut : entity work.axi_dongu_{tag}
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
    assert r = {const1c} report "sabit kayit 0x1C yanlis" severity failure;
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
    report "TB_SONUC dongu_{tag}: " & integer'image(n) & " bolum, " & integer'image(bad) & " hata";
    if bad = 0 and n > 0 then report "TB: GECTI"; else report "TB: KALDI" severity failure; end if;
    done <= true;
    wait;
  end process;
end architecture;
"""


def hx(v):
    return f"{v & 0xFFFFFFFF:08X}"


def expected(net, word_cyc, n_rand=20):
    """Test tohumlari 20000-20099 (gymnasium reset, Q24'e yuvarlanir) + n_rand zorlayici rastgele baslangic."""
    import gymnasium as gym
    act = fs.policy_q(net)
    inits = []
    for seed in range(20000, 20100):
        env = gym.make("CartPole-v1")
        env.reset(seed=seed)
        inits.append(tuple(fs.to_q(v) for v in env.unwrapped.state))
    rng = np.random.default_rng(7)
    lim = np.array([2.3, 2.0, 0.2, 2.0])
    for _ in range(n_rand):
        inits.append(tuple(fs.to_q(v) for v in rng.uniform(-lim, lim)))
    rows, R = [], []
    for s0 in inits:
        n, s, acts = fs.episode(s0, act)
        fell = int(_fell_last(s))
        lg = [0] * 16
        for i, a in enumerate(acts):
            lg[i // 32] |= a << (i % 32)
        rows.append(" ".join(hx(v) for v in s0) + f" {n} {fell} " + " ".join(hx(v) for v in s) +
                    f" {n * word_cyc} " + " ".join(hx(v) for v in lg))
        R.append(n)
    return rows, R


def _fell_last(s):
    x, _, th, _ = s
    return x > fs.X_LIM or x < -fs.X_LIM or th > fs.TH_LIM or th < -fs.TH_LIM


def test(path, parts=2):
    net = ref.load_net(path)
    tag, vhdl, wc, _, _ = generate(net)
    fn = f"{OUT}/axi_dongu_{tag}.vhd"
    open(fn, "w").write(vhdl)
    _, _, ph_end = schedule()
    const1c = (VERSION << 24) | (DEC << 16) | wc
    os.makedirs(TBD, exist_ok=True)
    tbf = f"{TBD}/tb_dongu_{tag}.vhd"
    open(tbf, "w").write(TB.format(tag=tag, const1c=f'x"{const1c:08X}"'))
    rows, R = expected(net, wc)
    ef = f"{TBD}/dongu_{tag}.txt"
    open(ef, "w").write(f"# {net['net_id']}: baslangic(4) adim dustu son(4) cevrim gunluk(16)\n" + "\n".join(rows) + "\n")
    print(f"{tag}: test bolumleri ort odul {np.mean(R[:100]):.2f}, rastgele {np.mean(R[100:]):.1f}")
    wd = os.path.join("/tmp", "ghdl_dongu_" + tag)
    os.makedirs(wd, exist_ok=True)
    root = os.getcwd()
    for c in (["ghdl", "-a", "--std=08", "-Wno-hide", os.path.join(root, fn), os.path.join(root, tbf)],
              ["ghdl", "-e", "--std=08", f"tb_dongu_{tag}"]):
        subprocess.run(c, check=True, cwd=wd)
    procs = []
    for i in range(parts):   # GHDL yavas (~7 s/bolum): bolumler paralel parcalara bolunur
        pf = f"{wd}/parca{i}.txt"
        open(pf, "w").write("\n".join(rows[i::parts]) + "\n")
        procs.append((tag, i, subprocess.Popen(["ghdl", "-r", "--std=08", f"tb_dongu_{tag}", f"-gBEKLENEN={pf}"], cwd=wd,
                                               stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)))
    return procs


def wait_all(procs):
    ok, toplam = True, {}
    for tag, i, pr in procs:
        out = pr.communicate()[0]
        lines = [l for l in out.splitlines() if "TB_SONUC" in l or "HATA" in l or "error" in l.lower()]
        print(f"  {tag} parca {i}: " + " | ".join(l.split("(report note): ")[-1] for l in lines[-3:]))
        gecti = pr.returncode == 0 and "TB: GECTI" in out
        ok = ok and gecti
        m = [l for l in lines if "TB_SONUC" in l]
        if m:
            n = int(m[-1].split(": ")[-1].split()[0])
            toplam[tag] = toplam.get(tag, 0) + (n if gecti else 0)
    for tag, n in toplam.items():
        print(f"{tag}: {n} bolum hatasiz")
    return ok

def c_step():
    """gen/fizik_sabit.py OPS -> C (ARM'da ayni sabit noktali adim, bit bit). >> isaretli sayida aritmetik (GCC/ARM)."""
    L = ["/* Otomatik uretildi: gen/gen_dongu.py (commit %s). Elle degistirmeyin.\n"
         " * CartPole adimi, sabit noktali Q8.24 (gen/fizik_sabit.py OPS ile bit bit ayni; PL IP'si de ayni listeden). */" % commit(),
         "#ifndef DONGU_FIZIK_H", "#define DONGU_FIZIK_H", "#include <stdint.h>",
         "#define DG_MUL(a, b, f) ((int64_t)(((int64_t)(a) * (int64_t)(b) + ((int64_t)1 << ((f) - 1))) >> (f)))",
         f"#define DG_X_LIM {fs.X_LIM}", f"#define DG_TH_LIM {fs.TH_LIM}",
         "/* s = {x, xd, th, thd}; a = eylem (0/1). Dusme olursa 1 dondurur. */",
         "static inline int dg_step(int32_t *s, int a)", "{",
         "    const int32_t x = s[0], xd = s[1], th = s[2], thd = s[3];"]
    for dst, a, b, ek, neg in fs.OPS:
        if b is None:
            p = a
        elif b.startswith("#"):
            p = f"DG_MUL({a}, {fs.CQ[b[1:]]}, {fs.FC[b[1:]]})"
        else:
            p = f"DG_MUL({a}, {b}, {fs.F})"
        if ek is None:
            e = None
        elif ek == "$F_A":
            e = f"(a ? {fs.F_TM} : -{fs.F_TM})"
        elif ek.startswith("$"):
            e = str(fs.c_q24(ek[1:]))
        else:
            e = ek
        rhs = p if e is None else (f"(int64_t){e} - {p}" if neg else f"(int64_t){e} + {p}")
        L.append(f"    const int32_t {dst} = (int32_t)({rhs});")
    L += ["    s[0] = nx; s[1] = nxd; s[2] = nth; s[3] = nthd;",
          "    return nx > DG_X_LIM || nx < -DG_X_LIM || nth > DG_TH_LIM || nth < -DG_TH_LIM;", "}", "#endif", ""]
    return "\n".join(L)


BOARD = "gen/out/dongu"
BASES = [0x43C00000, 0x43C10000]


def board(paths):
    """Kart programi icin: gen/out/dongu/dongu_data.h, dongu_fizik.h, aglarin C'si (d0_, d1_ onekiyle)."""
    os.makedirs(BOARD, exist_ok=True)
    open(f"{BOARD}/dongu_fizik.h", "w").write(c_step())
    H = [f"/* Otomatik uretildi: gen/gen_dongu.py (commit {commit()}). Elle degistirmeyin.", 
         " * Yonga ustu dongu IP'leri icin beklenen bolumler (gen/fizik_sabit.py, Python) ve tamsayi esikler. */",
         "#ifndef DONGU_DATA_H", "#define DONGU_DATA_H", "#include <stdint.h>"]
    for i, path in enumerate(paths):
        net = ref.load_net(path)
        tag, vhdl, wc, _, _ = generate(net)
        rows, R = expected(net, wc)
        n = len(rows)
        cols = [r.split() for r in rows]
        hexs = lambda v: f"(int32_t)0x{v}u"
        const1c = (VERSION << 24) | (DEC << 16) | wc
        TQ = fs.thr_q(net)
        assert all(sorted(r) == r for r in TQ), "esikler sirali olmali"
        P = f"D{i}_"
        H += [f"/* IP {i}: {net['net_id']} @0x{BASES[i]:08X}, adim {wc} cevrim, test ortalama odul {np.mean(R[:100]):.2f} */",
              f"#define {P}BASE 0x{BASES[i]:08X}u", f"#define {P}NET_ID \"{net['net_id']}\"", f"#define {P}TAG \"{tag}\"",
              f"#define {P}CONST1C 0x{const1c:08X}u", f"#define {P}WORD_CYC {wc}", f"#define {P}N {n}",
              f"static const int32_t {P.lower()}tq[64] = {{" + ", ".join(str(v) for r in TQ for v in r) + "};",
              f"static const int32_t {P.lower()}init[{n}][4] = {{" + ", ".join("{" + ", ".join(hexs(v) for v in c[0:4]) + "}" for c in cols) + "};",
              f"static const int16_t {P.lower()}steps[{n}] = {{" + ", ".join(c[4] for c in cols) + "};",
              f"static const uint8_t {P.lower()}fell[{n}] = {{" + ", ".join(c[5] for c in cols) + "};",
              f"static const int32_t {P.lower()}fin[{n}][4] = {{" + ", ".join("{" + ", ".join(hexs(v) for v in c[6:10]) + "}" for c in cols) + "};",
              f"static const uint32_t {P.lower()}log[{n}][16] = {{" + ",\n    ".join("{" + ", ".join(f"0x{v}u" for v in c[11:27]) + "}" for c in cols) + "};"]
        subprocess.run([sys.executable, "gen/gen_c.py", path, "--prefix", f"d{i}_", "--out", BOARD], check=True,
                       stdout=subprocess.DEVNULL)
    H += ["#endif", ""]
    open(f"{BOARD}/dongu_data.h", "w").write("\n".join(H))
    print(f"{BOARD}: dongu_data.h, dongu_fizik.h, ag C dosyalari")


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    os.makedirs(OUT, exist_ok=True)
    sch, ready, ph_end = schedule()
    print(f"cizelge: {len(fs.OPS)} islem, {sum(u is not None for _, u in sch)} carpma, {UNITS} birim, LAT {LAT}, "
          f"karar {DEC} cevrim, taahhut ph {ph_end}, adim {ph_end + 1} cevrim")
    for (dst, *_), (t, u) in zip(fs.OPS, sch):
        print(f"  {dst:6s} t={t:3d} birim={u} hazir={ready[dst]}")
    if "--board" in sys.argv:
        board(args)
        return
    if "--test" in sys.argv:
        procs = [pr for p in args for pr in test(p)]
        ok = wait_all(procs)
        print("DONGU TEST: " + ("GECTI" if ok else "KALDI"))
        sys.exit(0 if ok else 1)
    for path in args:
        net = ref.load_net(path)
        tag, vhdl, wc, _, _ = generate(net)
        fn = f"{OUT}/axi_dongu_{tag}.vhd"
        open(fn, "w").write(vhdl)
        print(fn)


if __name__ == "__main__":
    main()
