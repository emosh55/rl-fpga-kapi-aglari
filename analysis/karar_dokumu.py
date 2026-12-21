"""Bir kararin suresi nereye gidiyor: kartta olculen karar surelerinin parcalara ayrilmis hali (rapor, Sekil 3).

Sayilar kart olcumlerinden (ns, 100'luk gruplarin medyani / 100):
  CartPole: docs/termo_sonuc.md (sayim termometresi D=4 283 ns, ARM 2x32 t3 karar 457, FPGA karar 900.2),
            docs/m2_sonuc.md (PL 4 cevrim = 40 ns), docs/hk_sonuc.md (ARM float dogrusal 124.4).
  Pendubot: docs/pbk_sonuc.md (64: paketleme 567.4, PL sayaci 45 cevrim, FPGA karar 1440.8, NEON 2108.0),
            docs/pbk2_sonuc.md (64x32: PL sayaci 126 cevrim, FPGA karar 2281.1, NEON 3944.4).
FPGA satirlarinda veri yolu payi = karar - on islem - PL (yoklama okumalari dahil). NEON satiri girisi nicemleme
dahil tek parca (ARM'da ayri olculmedi).
Cikti: figs/karar_dokumu.png, figs/karar_dokumu.svg
"""
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import matplotlib.ticker
from matplotlib.patches import Patch

# Kategorik sira sabit (dataviz varsayilan paleti, acik yuzey; dogrulandi: 3 renk butun ciftlerde gecer)
ON, ARM, PL = "#00b894", "#257de0", "#f47230"
YOL = "#b9b8b3"   # veri yolu: notr gri (bekleme), kategorik bir renk degil
YAZI, IKINCIL, IZGARA, YUZEY = "#0b0b0b", "#52514e", "#e4e3df", "#fcfcfb"

# (etiket, [(parca, ns), ...])
SATIRLAR = [
    ("CartPole · ARM · doğrusal float", [("arm", 124.4)]),
    ("CartPole · ARM · kapı ağı 2x32", [("on", 283.0), ("arm", 457.0 - 283.0)]),
    ("CartPole · FPGA · kapı ağı", [("on", 283.0), ("yol", 900.2 - 283.0 - 40.0), ("pl", 40.0)]),
    None,
    ("Pendubot 64 · ARM NEON", [("arm", 2108.0)]),
    ("Pendubot 64 · FPGA çekirdeği", [("on", 567.4), ("yol", 1440.8 - 567.4 - 450.0), ("pl", 450.0)]),
    None,
    ("Pendubot 64x32 · ARM NEON", [("arm", 3944.4)]),
    ("Pendubot 64x32 · FPGA çekirdeği", [("on", 567.4), ("yol", 2281.1 - 567.4 - 1260.0), ("pl", 1260.0)]),
]
RENK = {"on": ON, "arm": ARM, "yol": YOL, "pl": PL}
YAZI_RENGI = {"on": YAZI, "arm": "#ffffff", "yol": YAZI, "pl": YAZI}


def main():
    plt.rcParams.update({"font.size": 9, "axes.edgecolor": IKINCIL, "axes.labelcolor": YAZI, "xtick.color": IKINCIL,
                         "ytick.color": YAZI, "font.family": "DejaVu Sans"})
    fig, ax = plt.subplots(figsize=(7.6, 4.3), facecolor=YUZEY)
    ax.set_facecolor(YUZEY)
    y, etiketler, konumlar = 0.0, [], []
    for s in SATIRLAR:
        if s is None:
            y += 0.55
            continue
        ad, parcalar = s
        x = 0.0
        for tur, ns in parcalar:
            # 2 px yuzey boslugu: kenar rengi yuzey
            ax.barh(y, ns, left=x, height=0.62, color=RENK[tur], edgecolor=YUZEY, linewidth=1.5, zorder=2)
            if ns >= 230 and len(parcalar) > 1:
                ax.text(x + ns / 2, y, f"{ns:,.0f}".replace(",", "."), ha="center", va="center", fontsize=7.5, color=YAZI_RENGI[tur],
                        zorder=3)
            x += ns
        ax.text(x + 45, y, f"{x:,.0f} ns".replace(",", "."), ha="left", va="center", fontsize=8.5, color=YAZI)
        etiketler.append(ad)
        konumlar.append(y)
        y += 1.0
    ax.set_yticks(konumlar)
    ax.set_yticklabels(etiketler)
    ax.invert_yaxis()
    ax.set_xlim(0, 4700)
    ax.xaxis.set_major_formatter(matplotlib.ticker.FuncFormatter(lambda v, _: f"{v:,.0f}".replace(",", ".")))
    ax.set_xlabel("Karar süresi, float gözlemden eyleme (ns, kartta ölçüldü)")
    ax.grid(True, axis="x", color=IZGARA, lw=0.8, zorder=0)
    for k in ("top", "right", "left"):
        ax.spines[k].set_visible(False)
    ax.tick_params(axis="y", length=0)
    ax.legend(handles=[Patch(color=ON, label="ARM'da ön işlem (termometre / 8 bit paketleme)"),
                       Patch(color=ARM, label="ARM'da ağ hesabı"),
                       Patch(color=YOL, label="AXI-Lite veri yolu (yazma, yoklama, okuma)"),
                       Patch(color=PL, label="PL'de hesap")],
              loc="upper right", frameon=False, fontsize=8)
    ax.set_title("Bir kararın süresi nereye gidiyor", color=YAZI, fontsize=10, loc="left")
    fig.tight_layout()
    fig.savefig("figs/karar_dokumu.png", dpi=200, facecolor=YUZEY)
    fig.savefig("figs/karar_dokumu.svg", facecolor=YUZEY)
    for s in SATIRLAR:
        if s:
            print(f"{s[0]:36s} " + "  ".join(f"{t}={ns:.0f}" for t, ns in s[1]) + f"  toplam={sum(n for _, n in s[1]):.0f}")


if __name__ == "__main__":
    main()
