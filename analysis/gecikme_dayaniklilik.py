"""Pendubot: karar suresi (kartta olculen) ile dayaniklilik puani (bulutta, 8 olcum ortalamasi) ayni grafikte.

Girdi:
  results/pbg_arm_2026-11-29.txt     gurbuz 8 agin ARM skaler / NEON karar suresi (pb_arm.c)
  results/pbk64_2026-11-29.txt       64 cekirdegi, FPGA karari (pbk_test.c)
  results/pbk6432_*.txt              64x32 cekirdegi, FPGA karari (varsa; yoksa tahmin bos daireyle cizilir)
  results/pendubot_gurultu_ozet.txt, results/pendubot_gurultu_ek_ozet.txt   "== 100 Hz ==" bolumu
  results/pb_f16_2026-12-02.txt, results/pendubot_gurultu_f16_ozet.txt   nominal egitilmis float 16 (karar ve puan)
Cikti: figs/gecikme_dayaniklilik.png, figs/gecikme_dayaniklilik.svg, ekrana tablo.

Dayaniklilik = 5 tohumun her birinde 8 olcumun (m1 * (1 + j*1e-12)) ortalamasi; nokta 5 tohumun ortalamasi, cubuk
tohumlarin en kucugu-en buyugu. Sure tohuma bagli degil (ayni boyut, ayni kod); s0 aginda olculdu. FPGA cekirdeginin
suresi agirliklara bagli degil (sabit cevrim), bu yuzden nominal 64 aginin cekirdegiyle olculen sure gurbuz 64 icin de
gecerli.
"""
import glob
import re

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

ESIK = 0.652          # gurbuz ustanin 8 olcumlu genel puaninin (0,752) 0,10 alti (docs/pendubot_sonuc.md, 2026-11-30)
TAHMIN_6432 = 1440.8 + 810.0   # 64 cekirdeginin olculen karari + 81 cevrim (24df564)


def csv_degerleri(yol, bas, bit):
    s = open(yol).read().replace("\r", "")
    return s.split(bas)[1].split(bit)[0].strip().splitlines()


def arm_sureleri():
    d = {}
    for l in csv_degerleri("results/pbg_arm_2026-11-29.txt", "CSV_BASLA", "CSV_BITTI")[1:]:
        tur, ad, bit, mac, yol, ns = l.split(",")
        if tur == "karar":
            d[(ad.replace("K-", "").replace("_s0", ""), yol)] = (float(ns), int(mac))
    return d


def fpga_karari(yol):
    for l in csv_degerleri(yol, "CSV_BASLA", "CSV_BITTI"):
        if l.startswith("fpga_karar,"):
            return float(l.split(",")[1])
    raise ValueError(yol)


def arm_sureleri_f16():
    d = {}
    for l in csv_degerleri("results/pb_f16_2026-12-02.txt", "CSV_BASLA", "CSV_BITTI")[1:]:
        tur, ad, bit, mac, yol, ns = l.split(",")
        if tur == "karar" and ad == "K-16_b0_s0":
            d[("16_b0", yol)] = (float(ns), int(mac))
    return d


def dayaniklilik(yollar=("results/pendubot_gurultu_ozet.txt", "results/pendubot_gurultu_ek_ozet.txt"), yalniz=None):
    d = {}
    for yol in yollar:
        s = open(yol).read().split("== 100 Hz ==")[1].split("==")[0]
        for l in s.splitlines():
            p = l.split()
            if len(p) >= 4 and p[0].startswith("K-") and re.match(r"s\d|ort", p[1]):
                ad = p[0].replace("K-", "")
                if yalniz and ad not in yalniz:
                    continue
                e = d.setdefault(ad, {"tohum": []})
                if p[1] == "ort":
                    e["ort"] = float(p[3])
                else:
                    e["tohum"].append(float(p[3]))
    return d


def main():
    arm = arm_sureleri()
    arm.update(arm_sureleri_f16())
    day = dayaniklilik()
    # nominal egitilmis float 16 (gurbuz egitilmedi; ayni 8 olcumlu puan, 2026-12-02)
    day.update(dayaniklilik(("results/pendubot_gurultu_f16_ozet.txt",), yalniz={"16_b0"}))
    fpga = {"64_b8_m": (fpga_karari("results/pbk64_2026-11-29.txt"), True)}
    f6432 = sorted(glob.glob("results/pbk6432_*.txt"))
    fpga["64x32_b8_m"] = (fpga_karari(f6432[-1]), True) if f6432 else (TAHMIN_6432, False)

    satir = []
    for ad, e in day.items():
        neon, mac = arm[(ad, "neon")]
        sk, _ = arm[(ad, "skaler")]
        assert len(e["tohum"]) == 5, ad
        satir.append((ad, mac, e["ort"], min(e["tohum"]), max(e["tohum"]), sk, neon, fpga.get(ad)))
    satir.sort(key=lambda r: r[6])
    print(f"{'ag':12s} {'MAC':>5s} {'puan':>6s} {'tohum min-max':>14s} {'skaler':>8s} {'NEON':>7s} {'FPGA':>12s}")
    for ad, mac, o, lo, hi, sk, ne, fp in satir:
        fs = "" if fp is None else f"{fp[0]:.0f}" + ("" if fp[1] else " (tahmin)")
        print(f"{ad:12s} {mac:5d} {o:6.3f} {lo:6.3f}-{hi:6.3f} {sk:8.0f} {ne:7.0f} {fs:>12s}")

    MAVI, TURUNCU = "#2a78d6", "#eb6834"
    YAZI, IKINCIL, IZGARA, YUZEY = "#0b0b0b", "#52514e", "#e4e3df", "#fcfcfb"
    plt.rcParams.update({"font.size": 9, "axes.edgecolor": IKINCIL, "axes.labelcolor": YAZI, "xtick.color": IKINCIL,
                         "ytick.color": IKINCIL, "font.family": "DejaVu Sans"})
    fig, ax = plt.subplots(figsize=(7.2, 4.4), facecolor=YUZEY)
    ax.set_facecolor(YUZEY)

    ax.axhline(ESIK, color=IKINCIL, lw=1, ls=(0, (4, 3)), zorder=1)
    ax.text(0.08, ESIK - 0.008, "eşik 0,652", color=IKINCIL, fontsize=8, ha="left", va="top")

    ETIKET = {"64_b8_m": "64", "96_b8_m": "96", "32x32_b8_m": "32x32", "128_b8_m": "128", "48x48_b8_m": "48x48",
              "64x32_b8_m": "64x32", "64x64_b8_m": "64x64", "64_b0": "64 float",
              "16_b0": "16 float\n(nominal eğitim)"}
    KAYMA = {"16_b0": (-0.12, 0.0), "64_b0": (0.10, 0.0), "128_b8_m": (-0.10, 0.012), "48x48_b8_m": (0.10, -0.012)}
    for ad, mac, o, lo, hi, sk, ne, fp in satir:
        x = ne / 1000
        dolu = not ad.endswith("_b0")
        ax.plot([x, x], [lo, hi], color=MAVI, lw=1.2, alpha=0.45, zorder=2, solid_capstyle="round")
        ax.scatter([x], [o], s=46, color=MAVI if dolu else YUZEY, edgecolor=MAVI if not dolu else YUZEY,
                   linewidth=1.6 if not dolu else 2, zorder=4)
        dx, dy = KAYMA.get(ad, (0.10, 0.0))
        ax.text(x + dx, o + dy, ETIKET[ad], color=YAZI, fontsize=8.5, va="center", ha="left" if dx > 0 else "right")
        if fp is not None:
            xf = fp[0] / 1000
            ax.annotate("", xy=(xf + 0.06, o), xytext=(x - 0.08, o),
                        arrowprops=dict(arrowstyle="-|>", color=IKINCIL, lw=0.9, shrinkA=0, shrinkB=0), zorder=3)
            ax.scatter([xf], [o], s=46, color=TURUNCU if fp[1] else YUZEY, edgecolor=YUZEY if fp[1] else TURUNCU,
                       linewidth=2 if fp[1] else 1.6, zorder=5)
            ax.text(xf - 0.10, o, (f"{xf:.2f} µs" + ("" if fp[1] else " (tahmin)")).replace(".", ","), color=IKINCIL,
                    fontsize=7.5, ha="right", va="center")

    from matplotlib.lines import Line2D
    h = [Line2D([], [], marker="o", ls="", markersize=7, markerfacecolor=MAVI, markeredgecolor=YUZEY,
                label="8 bit ağ, ARM NEON (kartta)"),
         Line2D([], [], marker="o", ls="", markersize=7, markerfacecolor=YUZEY, markeredgecolor=MAVI,
                label="float ağ, ARM NEON (kartta)"),
         Line2D([], [], marker="o", ls="", markersize=7, markerfacecolor=TURUNCU, markeredgecolor=YUZEY,
                label="aynı ağ, FPGA çekirdeği (kartta)")]
    if not fpga["64x32_b8_m"][1]:
        h.append(Line2D([], [], marker="o", ls="", markersize=7, markerfacecolor=YUZEY, markeredgecolor=TURUNCU,
                        label="FPGA çekirdeği, tahmin"))
    ax.legend(handles=h, loc="lower right", frameon=False, fontsize=8)

    from matplotlib.ticker import FuncFormatter
    ax.yaxis.set_major_formatter(FuncFormatter(lambda v, _: f"{v:.1f}".replace(".", ",")))
    ax.set_xlim(0, 7.2)
    ax.set_ylim(0.2, 0.8)
    ax.set_xlabel("Karar süresi, gözlem → eylem (µs)")
    ax.set_ylabel("Dayanıklılık puanı (100 Hz, 8 ölçüm ort.)")
    ax.set_title("Pendubot: FPGA aynı 8 bit ağı sola taşıyor, float 16 ikisinden de solda", color=YAZI,
                 fontsize=10, loc="left")
    ax.grid(True, color=IZGARA, lw=0.8)
    ax.set_axisbelow(True)
    for sp in ("top", "right"):
        ax.spines[sp].set_visible(False)
    fig.tight_layout()
    fig.savefig("figs/gecikme_dayaniklilik.png", dpi=200, facecolor=YUZEY)
    fig.savefig("figs/gecikme_dayaniklilik.svg", facecolor=YUZEY)


if __name__ == "__main__":
    main()
