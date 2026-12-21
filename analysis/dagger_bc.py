"""DAgger kontrolu ozeti (train/dagger_bc.sh): Pendubot 6 Nm, ayni mimari ve tohumlar, DAgger ile esit guncellemeli BC.
Girdi: results/klasik_pendubot_t6_K-<ag>_s<t>.json (DAgger, ozgun) ve ..._K-<ag>_bc_s<t>.json (--bc_esit).
Cikti: results/dagger_bc_ozet.txt, figs/dagger_bc.png ve .svg (tur basina secim kumesi puani, 5 tohum ortalamasi ve
tohum araligi; her turda 5000 guncelleme, DAgger turlarinda 20 yeni bolum).
Kullanim: python analysis/dagger_bc.py"""
import json, os
import numpy as np

AGLAR = [("64_b8_m", "8 bit MLP 64 (960 MAC)"), ("16_b0", "float MLP 16 (240 MAC)")]
TOHUM = range(5)
ESIK = 0.90


def oku(h, bc, s):
    f = f"results/klasik_pendubot_t6_K-{h}{'_bc' if bc else ''}_s{s}.json"
    return json.load(open(f)) if os.path.exists(f) else None


def main():
    sat = ["DAgger kontrolu: Pendubot 6 Nm, esit guncellemeli BC (train/klasik.py --bc_esit) ile DAgger",
           "Her iki kolda 5 tur x 5000 guncelleme; en iyi tur secim kumesiyle (10000-10099) secilir, test 20000-20099.",
           "DAgger turunda 20 bolum ogrenci oynar, durumlari usta etiketler; BC'de veri ustanin 50.000 durumunda kalir.", ""]
    E = {}
    for h, ad in AGLAR:
        sat.append(f"== {ad} ==")
        sat.append(f"{'tohum':>5} {'kol':>6} | {'secim, tur 0..4':<36} | {'secilen':>7} {'test':>6} {'>=0,90':>6}")
        for bc in (False, True):
            S, T = [], []
            for s in TOHUM:
                d = oku(h, bc, s)
                if d is None:
                    sat.append(f"{s:>5} {'BC' if bc else 'DAgger':>6} | (yok)")
                    continue
                sec = [t["secim_norm"] for t in d["turlar"]]
                S.append(sec)
                T.append(d["test_norm"])
                sat.append(f"{s:>5} {'BC' if bc else 'DAgger':>6} | {' '.join(f'{v:6.3f}' for v in sec):<36} | "
                           f"{d['secilen_tur']:>7} {d['test_norm']:6.3f} {'evet' if d['test_norm'] >= ESIK else 'hayir':>6}")
            if T:
                E[(h, bc)] = (np.array(S), np.array(T))
        for bc in (False, True):
            if (h, bc) in E:
                S, T = E[(h, bc)]
                sat.append(f"  {'BC    ' if bc else 'DAgger'} test ort {T.mean():.3f} (en dusuk {T.min():.3f}), gecen "
                           f"{int((T >= ESIK).sum())}/{len(T)}; secim ort tur basina "
                           + " ".join(f"{v:.3f}" for v in S.mean(0)))
        if (h, False) in E and (h, True) in E:
            ayni = [abs(oku(h, False, s)["turlar"][0]["secim_norm"] - oku(h, True, s)["turlar"][0]["secim_norm"]) < 1e-9
                    for s in TOHUM if oku(h, False, s) and oku(h, True, s)]
            sat.append(f"  tur 0 (ikisinde de ayni egitim) birebir ayni: {sum(ayni)}/{len(ayni)} tohum")
            sat.append(f"  DAgger - BC (test ort): {E[(h, False)][1].mean() - E[(h, True)][1].mean():+.3f}")
        sat.append("")
    open("results/dagger_bc_ozet.txt", "w").write("\n".join(sat) + "\n")
    print("\n".join(sat))
    if len(E) < 2 * len(AGLAR):
        print("sekil atlandi: eksik kosular var")
        return
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    MAVI, TURUNCU = "#2a78d6", "#eb6834"
    YAZI, IKINCIL, IZGARA, YUZEY = "#0b0b0b", "#52514e", "#e4e3df", "#fcfcfb"
    plt.rcParams.update({"font.size": 9, "axes.edgecolor": IKINCIL, "axes.labelcolor": YAZI, "xtick.color": IKINCIL,
                         "ytick.color": IKINCIL, "font.family": "DejaVu Sans"})
    fig, axs = plt.subplots(1, 2, figsize=(7.2, 3.5), facecolor=YUZEY, sharey=True)
    x = np.arange(5)
    for ax, (h, ad) in zip(axs, AGLAR):
        ax.set_facecolor(YUZEY)
        ax.grid(axis="y", color=IZGARA, lw=0.8)
        ax.set_axisbelow(True)
        for sp in ("top", "right"):
            ax.spines[sp].set_visible(False)
        ax.axhline(ESIK, color=IKINCIL, lw=1, ls=(0, (4, 3)))
        for bc, renk, etiket in ((False, MAVI, "DAgger"), (True, TURUNCU, "yalnızca uzman verisi (BC)")):
            S = E[(h, bc)][0]
            ax.fill_between(x, S.min(0), S.max(0), color=renk, alpha=0.15, lw=0)
            ax.plot(x, S.mean(0), color=renk, lw=2, marker="o", markersize=5, markeredgecolor=YUZEY, label=etiket)
        ax.set_title(ad, fontsize=9, color=YAZI, loc="left")
        ax.set_xticks(x)
        ax.set_xticklabels([f"{i}\n{5000 * (i + 1) // 1000}k" for i in x])
        ax.set_xlabel("tur (toplam güncelleme)")
    axs[0].set_ylabel("seçim kümesinde normalize puan")
    axs[0].text(4, ESIK + 0.015, "0,90", color=IKINCIL, fontsize=8, ha="right")
    tut, ad_ = axs[1].get_legend_handles_labels()
    fig.legend(tut, ad_, loc="lower center", ncol=2, frameon=False, fontsize=8)
    fig.tight_layout(rect=(0, 0.07, 1, 1))
    os.makedirs("figs", exist_ok=True)
    for uz in ("png", "svg"):
        fig.savefig(f"figs/dagger_bc.{uz}", dpi=200, facecolor=YUZEY)
    print("figs/dagger_bc.png, figs/dagger_bc.svg")


if __name__ == "__main__":
    main()
