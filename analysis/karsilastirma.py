"""Karsilastirma tablosu + kesisim grafigi (yalnizca karttan olculmus sayilar, results/*.csv).
Cikti: docs/karsilastirma.md, figs/kesisim.png, figs/kesisim.svg
Kullanim: python analysis/karsilastirma.py
Kaynaklar:
  results/m2_termo_2026-11-20.csv  CartPole/Acrobot: kapi agi FPGA karari ve yalnizca-ARM kapi aglari (sayim termometresi)
  results/m3_lunar_2026-11-20.csv  LunarLander: ayni (ilk -O2 kosusu)
  results/neon_arm_2026-11-23.csv  ARM skaler / NEON klasik aglar
  results/hk_test_2026-11-23.csv   hls4ml IP'leri (FPGA karari, paketleme dahil)
  results/ooc_kaynak_2026-11-23.csv, results/hls_kaynak_2026-11-23.csv  LUT
Test puanlari (5 tohum) docs/h1_guven.md ve docs/neon_sonuc.md / klasik JSON'larindan elle (TEST sozlugu)."""
import csv, os
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

R = "results/"
GOREV = {"cartpole": "CartPole", "acrobot": "Acrobot", "lunarlander": "LunarLander"}


def m2():
    """m2_termo: 'task,...' bolumu = FPGA IP'leri, 'arm_task,...' bolumu = yalnizca-ARM kapi aglari."""
    fpga, arm, bas = {}, [], None
    kapi1024 = {"cartpole": 1980, "acrobot": 2011}
    for s in open(R + "m2_termo_2026-11-20.csv"):
        c = s.strip().split(",")
        if c[0] in ("termo", "task", "arm_task"):
            bas = c; continue
        r = dict(zip(bas, c))
        if bas[0] == "task":
            fpga[r["task"]] = float(r["fpga_karar_sayim_ns"])
            if "2x1024" in r["net_id"]:   # buyuk IP'ler ARM'da da olculdu
                arm.append((r["task"], kapi1024[r["task"]], float(r["arm_karar_sayim_ns"]), r["net_id"]))
        elif bas[0] == "arm_task":
            arm.append((r["arm_task"], int(r["kapi"]), float(r["arm_karar_sayim_ns"]), r["net_id"]))
    return fpga, arm


def m3():
    # yalnizca ilk (-O2) kosu: dosyadaki "# -O3" satirindan once
    satirlar = open(R + "m3_lunar_2026-11-20.csv").read().split("# -O3")[0].splitlines()
    fpga, arm = None, []
    for s in satirlar:
        c = s.split(",")
        if c[0] == "ip" and c[1] == "lunarlander":
            fpga = float(c[9])
            arm.append(("lunarlander", int(c[3]), float(c[10]), c[2]))
        elif c[0] == "arm" and c[1] == "lunarlander":
            arm.append(("lunarlander", int(c[3]), float(c[5]), c[2]))
    return {"lunarlander": fpga}, arm


def neon():
    out = {}
    for r in csv.DictReader(l for l in open(R + "neon_arm_2026-11-23.csv")):
        if r["tur"] == "klasik":
            out[(r["task"], r["ad"])] = (float(r["skaler_ns"]), float(r["neon_ns"]), int(r["D_ya_da_MAC"]))
    return out


def hk():
    out = {}
    for s in open(R + "hk_test_2026-11-23.csv"):
        c = s.strip().split(",")
        if c[0] == "ip" and c[1] != "task":
            out[c[2]] = dict(W=int(c[3]), mac=int(c[4]), paket=float(c[5]), ag=float(c[6]), karar=float(c[7]),
                             arm=float(c[8]), neon=float(c[9]))
    return out


def lut():
    return {r["etiket"]: int(r["lut"]) for r in csv.DictReader(open(R + "ooc_kaynak_2026-11-23.csv"))}


# Kapi aglari: 5 tohumlu test norm (ortalama, gecen), docs/h1_guven.md (tau secim kumesiyle secilmis satirlar)
TEST = {
    ("cartpole", "G-2x32"): "0.999, 5/5", ("cartpole", "G-2x1024"): "0.993, 5/5",
    ("acrobot", "G-2x48"): "0.973, 5/5", ("acrobot", "G-2x1024"): "0.996, 5/5",
    ("lunarlander", "G-2x256"): "0.934, 5/5", ("lunarlander", "G-2x1024"): "0.973, 5/5",
}


def klasik_test(t, ad):
    """Klasik ogrenci: results/klasik_<gorev>_K-<ad>_s*.json test_norm ortalamasi ve 0.90'i gecen tohum."""
    import glob, json
    v = [json.load(open(f))["test_norm"] for f in sorted(glob.glob(f"{R}klasik_{t}_K-{ad}_s*.json"))]
    return f"{sum(v) / len(v):.3f}, {sum(x >= .9 for x in v)}/{len(v)}"


EN_KUCUK = {"cartpole": "G-2x32_k16_tau3_s0", "acrobot": "G-2x48_k16_tau3_s0", "lunarlander": "G-2x256_k16_tau8_s0"}
EN_BUYUK = {"cartpole": "G-2x1024_k16_tau23_s0", "acrobot": "G-2x1024_k16_tau18_s0", "lunarlander": "G-2x1024_k16_tau16_s0"}
OOC = {"G-2x32_k16_tau3_s0": "cp_g2x32t3_s0", "G-2x48_k16_tau3_s0": "ac_g2x48t3_s0",
       "G-2x256_k16_tau8_s0": "ll_g2x256t8_s0", "G-2x1024_k16_tau23_s0": "cp_g2x1024t23_s0",
       "G-2x1024_k16_tau18_s0": "ac_g2x1024t18_s0", "G-2x1024_k16_tau16_s0": "ll_g2x1024t16_s0"}
HK_TAG = {"cartpole": "cp_lin4", "acrobot": "ac_lin4", "lunarlander": "ll_lin4"}
HK_LUT = {"cp_lin4": 195, "ac_lin4": 263, "ll_lin4": 479, "ll_32": 8395}   # yonlendirilmis, docs/hk_sonuc.md
W = {"cartpole": 2, "acrobot": 3, "lunarlander": 4}


def main():
    f2, a2 = m2(); f3, a3 = m3()
    fpga = {**f2, **f3}
    arm = a2 + a3
    nn, h, L = neon(), hk(), lut()
    armd = {(t, n): (g, ns) for t, g, ns, n in arm}

    rows = []   # (gorev, politika, nerede, boyut, LUT, test, karar_ns)
    for t in GOREV:
        s, ne, mac = nn[(t, "K-lin_b0_s0")]
        best_lin = min(s, ne)
        rows.append((t, "doğrusal float", "ARM " + ("NEON" if ne < s else "skaler"), f"{mac} MAC", "-",
                     klasik_test(t, "lin_b0"), best_lin))
        s4 = nn[(t, "K-lin_b4_s0")][0]
        rows.append((t, "doğrusal 4 bit", "ARM skaler", f"{mac} MAC", "-", klasik_test(t, "lin_b4"), s4))
        hh = h[HK_TAG[t]]
        rows.append((t, "doğrusal 4 bit (hls4ml)", f"FPGA, W={hh['W']}", f"{mac} MAC", str(HK_LUT[HK_TAG[t]]),
                     klasik_test(t, "lin_b4"), hh["karar"]))
        k = EN_KUCUK[t]; g, ns = armd[(t, k)]
        kisa = k.split("_")[0]
        rows.append((t, f"kapı ağı {kisa[2:]} (yeten en küçük)", "ARM skaler", f"{g} kapı", "-", TEST[(t, kisa)], ns))
        rows.append((t, f"kapı ağı {kisa[2:]} (yeten en küçük)", f"FPGA, W={W[t]}", f"{g} kapı", str(L[OOC[k]]),
                     TEST[(t, kisa)], fpga[t]))
        k = EN_BUYUK[t]; g, ns = armd[(t, k)]
        rows.append((t, "kapı ağı 2x1024", "ARM skaler", f"{g} kapı", "-", TEST[(t, "G-2x1024")], ns))
        rows.append((t, "kapı ağı 2x1024", f"FPGA, W={W[t]}", f"{g} kapı", str(L[OOC[k]]), TEST[(t, "G-2x1024")],
                     fpga[t]))
        if t == "lunarlander":
            s, ne, mac = nn[(t, "K-32_b8_s0")]
            rows.append((t, "MLP 32 gizli, 8 bit", "ARM skaler", f"{mac} MAC", "-", klasik_test(t, "32_b8"), s))
            rows.append((t, "MLP 32 gizli, 8 bit", "ARM NEON", f"{mac} MAC", "-", klasik_test(t, "32_b8"), ne))
            rows.append((t, "MLP 32 gizli, 8 bit (hls4ml)", "FPGA, W=2", f"{mac} MAC", str(HK_LUT["ll_32"]),
                         klasik_test(t, "32_b8"), h["ll_32"]["karar"]))

    os.makedirs("figs", exist_ok=True)
    kes = {}
    for t in GOREV:
        pts = sorted({(g, ns) for tt, g, ns, n in arm if tt == t})
        for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
            if y0 <= fpga[t] <= y1:
                kes[t] = x0 + (fpga[t] - y0) * (x1 - x0) / (y1 - y0); break
    md = ["# Karşılaştırma: gözlemden eyleme karar süresi, kartta ölçülen", "",
          "Otomatik: `python analysis/karsilastirma.py`. Tüm süreler Arty Z7-10 üzerinde ölçüldü (ARM 650 MHz, PL 100 MHz,",
          "-O2, 100'lük grup medyanı / 100). Karar = float gözlem ARM'da → eylem ARM'da; FPGA satırlarında ARM'daki ön",
          "işlem (kapı ağında sayım termometresi, hls4ml'de int8 paketleme) ve AXI-Lite gidiş-dönüşü dahil.",
          "Kaynaklar: results/m2_termo_2026-11-20.csv, m3_lunar_2026-11-20.csv (ilk -O2 koşusu), neon_arm_2026-11-23.csv,",
          "hk_test_2026-11-23.csv; LUT: ooc_kaynak_2026-11-23.csv (kapı ağı, OOC), docs/hk_sonuc.md (hls4ml, yönlendirilmiş).",
          "Test norm: tohum ortalaması ve 0.90'ı geçen tohum (kapı ağı: docs/h1_guven.md; klasik: results/klasik_*.json).",
          "Aynı ağın ARM süresi koşudan koşuya %1-5 oynuyor (ör. LunarLander doğrusal 4 bit 869-916 ns); burada NEON koşusu kullanıldı.", ""]
    for t, ad in GOREV.items():
        rr = [r for r in rows if r[0] == t]
        enh = min(r[6] for r in rr)
        md += [f"## {ad}", "", "| Politika | Nerede | Boyut | LUT | Test norm | Karar (ns) | En hızlıya oran |",
               "|---|---|---|---|---|---|---|"]
        for r in sorted(rr, key=lambda r: r[6]):
            md.append(f"| {r[1]} | {r[2]} | {r[3]} | {r[4]} | {r[5]} | {r[6]:.0f} | {r[6] / enh:.2f}x |")
        md.append("")
    md += ["## Okuma", "",
           "- Her görevde en hızlı karar ARM'daki doğrusal politika. Üç görevin hiçbiri doğrusal olmayan bir politika gerektirmiyor.",
           "- FPGA kararı ağ boyutundan bağımsız (görev başına sabit: kelime sayısı W'ye bağlı). ARM'daki kapı ağı süresi kapı",
           "  sayısıyla doğrusal artıyor. Kesişim (ölçülen iki komşu ağ arasında doğrusal): " + ", ".join(f"{GOREV[t]} ~{kes[t]:.0f}" for t in GOREV) + " kapı (figs/kesisim.png).",
           "- Yeten en küçük kapı ağı CartPole ve Acrobot'ta kesişimin altında (ARM önde), LunarLander'da üstünde (FPGA 1.31x önde;",
           "  sınır kırılgan, docs/k_tarama_sonuc.md).",
           "- 2x1024'te FPGA 4.5-6.4x önde; ama bu ağlara bu görevlerde gerek yok.",
           "- hls4ml IP'leri de aynı tabloya düşüyor: karar süresinin çoğu ARM'daki int8 paketleme + AXI (docs/hk_sonuc.md).",
           ""]
    open("docs/karsilastirma.md", "w").write("\n".join(md))

    # --- kesisim grafigi: gorev basina bir panel, x = kullanilan kapi, y = karar suresi (ikisi de log)
    MAVI, TURUNCU = "#2a78d6", "#eb6834"
    YAZI, IKINCIL, IZGARA, YUZEY = "#0b0b0b", "#52514e", "#e4e3df", "#fcfcfb"
    plt.rcParams.update({"font.size": 9, "axes.edgecolor": IKINCIL, "axes.labelcolor": YAZI, "xtick.color": IKINCIL,
                         "ytick.color": IKINCIL, "font.family": "DejaVu Sans"})
    fig, axs = plt.subplots(1, 3, figsize=(11, 3.9), sharey=True, facecolor=YUZEY)
    for ax, (t, ad) in zip(axs, GOREV.items()):
        ax.set_facecolor(YUZEY)
        pts = sorted({(g, ns) for tt, g, ns, n in arm if tt == t})
        xs, ys = [p[0] for p in pts], [p[1] for p in pts]
        ax.plot(xs, ys, color=MAVI, lw=2, solid_capstyle="round", zorder=3, label="Kapı ağı, ARM")
        ax.scatter(xs, ys, s=36, color=MAVI, edgecolor=YUZEY, linewidth=2, zorder=4)
        ax.axhline(fpga[t], color=TURUNCU, lw=2, zorder=2, label="Kapı ağı, FPGA (her boyut)")
        lin = min(nn[(t, "K-lin_b0_s0")][:2])
        ax.axhline(lin, color=MAVI, lw=1.2, ls=(0, (1, 2)), zorder=2, label="Doğrusal float, ARM")
        ax.axhline(h[HK_TAG[t]]["karar"], color=TURUNCU, lw=1.2, ls=(0, (4, 3)), zorder=2,
                   label="Doğrusal 4 bit hls4ml, FPGA")
        g0 = armd[(t, EN_KUCUK[t])][0]
        ax.axvline(g0, color="#b5b4ae", lw=1, zorder=1)
        ax.text(g0 * 1.06, 8500, f"yeten en küçük\nkapı ağı ({g0})", color=IKINCIL, fontsize=8, va="top")
        # kesisim: ARM dogrusunun FPGA cizgisini kestigi kapi (dogrusal ara degerleme)
        if t in kes:
                xc = kes[t]
                ax.annotate(f"kesişim ≈ {xc:.0f} kapı", (xc, fpga[t]), xytext=(xc * 1.25, fpga[t] * 0.55),
                            fontsize=8, color=YAZI, arrowprops=dict(arrowstyle="-", color=IKINCIL, lw=0.8))
        ax.text(2400, fpga[t] * 1.06, f"FPGA {fpga[t]:.0f} ns", color=YAZI, fontsize=8, ha="right", va="bottom")
        ax.set_xscale("log"); ax.set_yscale("log")
        ax.set_xlim(40, 2600); ax.set_ylim(90, 9000)
        from matplotlib.ticker import FixedLocator, NullLocator, FuncFormatter
        ax.xaxis.set_major_locator(FixedLocator([50, 100, 200, 500, 1000, 2000]))
        ax.yaxis.set_major_locator(FixedLocator([100, 200, 500, 1000, 2000, 5000]))
        for a in (ax.xaxis, ax.yaxis):
            a.set_minor_locator(NullLocator()); a.set_major_formatter(FuncFormatter(lambda v, _: f"{v:.0f}"))
        ax.set_title(ad, color=YAZI, fontsize=10, loc="left")
        ax.set_xlabel("Kullanılan kapı sayısı")
        ax.grid(True, which="major", color=IZGARA, lw=0.8); ax.set_axisbelow(True)
        for sp in ("top", "right"):
            ax.spines[sp].set_visible(False)
    axs[0].set_ylabel("Karar süresi, gözlem → eylem (ns)")
    hnd, lab = axs[0].get_legend_handles_labels()
    fig.legend(hnd, lab, loc="upper center", ncol=4, frameon=False, fontsize=8.5, bbox_to_anchor=(0.5, 1.0))
    fig.tight_layout(rect=(0, 0, 1, 0.92))
    fig.savefig("figs/kesisim.png", dpi=200, facecolor=YUZEY)
    fig.savefig("figs/kesisim.svg", facecolor=YUZEY)
    print("\n".join(md))


if __name__ == "__main__":
    main()
