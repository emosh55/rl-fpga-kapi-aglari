"""Yarisma dayaniklilik puaninin sayisal gurultusu.

robustness_v2 puani kayan nokta duzeyinde kaotik: m1'i 1e-12 oraninda degistirmek 722 bolumun ~%24'unun sonucunu
cevirebiliyor. Bu betik her politika icin puani N kez, m1 * (1 + j * 1e-12) (j = 0..N-1) ile olcer; j = 0 degismemis
fizik. Cikti: politika basina ortalama, std, en kucuk, en buyuk ve j = 0'a gore cevrilen bolum orani.

  python train/pendubot_gurultu.py                        # varsayilan aglar, 5 tohum, 100 Hz ve 500 Hz +8 ms, N=8
  python train/pendubot_gurultu.py --ag K-128_b8_m --n 16
"""
import argparse, csv, os, sys, time
from multiprocessing import Pool
import numpy as np

KOK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
sys.path.insert(0, os.path.join(KOK, "train"))
sys.path.insert(0, os.path.join(KOK, "gen"))
import pendubot_saglam as ps
import pendubot_hiz as ph

AYARLAR = {"100": (5, 0), "500": (1, 0), "500+8": (1, 4)}   # ad -> (k, ek_gec adim); 500 Hz'de 1 adim = 2 ms
EPS = 1e-12


def is_(arg):
    on, ad, tohum, ayar, j = arg
    os.environ["OMP_NUM_THREADS"] = "1"
    t0 = time.time()
    P0 = ps.parametreler()
    P0["m1"] *= 1.0 + j * EPS
    B = ps.bolumler(P0)
    k, ek = AYARLAR[ayar]
    xf, st = ph.benzet2(B, ps.politika_yukle(ad, tohum, on), k, ek, iz=True)
    ok = ps.basari(xf)
    st = {a: np.asarray(st[a], dtype=np.float32) for a in ("ilk_tepe", "tepe_son5")}
    return (on, ad, tohum, ayar, j), np.asarray(ok, dtype=bool), ps.puanlar(B, ok)["genel"], st, time.time() - t0


def main():
    pa = argparse.ArgumentParser()
    pa.add_argument("--on", default="pendubot_t6r")
    pa.add_argument("--ag", nargs="+", default=["usta", "K-64_b8_m", "K-128_b8_m", "K-64x32_b8_m"])
    pa.add_argument("--tohum", type=int, nargs="+", default=[0, 1, 2, 3, 4])
    pa.add_argument("--ayar", nargs="+", default=["100", "500+8"], choices=list(AYARLAR))
    pa.add_argument("--n", type=int, default=8)
    pa.add_argument("--is", dest="n_is", type=int, default=max(1, (os.cpu_count() or 2) - 1))
    pa.add_argument("--cikti", default="results/pendubot_gurultu")
    a = pa.parse_args()
    os.environ.setdefault("OMP_NUM_THREADS", "1")
    L = [(a.on, ad, s, ay, j) for ay in a.ayar for ad in a.ag for s in ([0] if ad == "usta" else a.tohum)
         for j in range(a.n)]
    print(f"{len(L)} is, ayni anda {a.n_is}", flush=True)
    OK, G, ST = {}, {}, {}
    t0 = time.time()
    with Pool(a.n_is) as havuz:
        for i, (key, ok, g, st, sure) in enumerate(havuz.imap_unordered(is_, L)):
            OK[key], G[key], ST[key] = ok, g, st
            if (i + 1) % 20 == 0 or i + 1 == len(L):
                print(f"  {i + 1}/{len(L)} ({time.time() - t0:.0f} s)", flush=True)
    satir = []
    for ay in a.ayar:
        for ad in a.ag:
            for s in ([0] if ad == "usta" else a.tohum):
                g = np.array([G[(a.on, ad, s, ay, j)] for j in range(a.n)])
                cev = np.mean([np.mean(OK[(a.on, ad, s, ay, j)] != OK[(a.on, ad, s, ay, 0)]) for j in range(1, a.n)])
                satir.append(dict(ayar=ay, ag=ad, tohum=s, n=a.n, genel_j0=round(g[0], 4), ort=round(g.mean(), 4),
                                  std=round(g.std(ddof=1), 4), en_kucuk=round(g.min(), 4), en_buyuk=round(g.max(), 4),
                                  cevrilen_bolum=round(cev, 3), **{f"j{j}": round(g[j], 4) for j in range(a.n)}))
    # bolum basina: basari (j x bolum) ve j = 0 davranisi (ilk_tepe: aci kutusuna ilk giris s; tepe_son5: son 5 s'de
    # aci kutusunda gecen oran); train/pendubot_kritik.py bunlari kullanir
    D = {}
    for (on, ad, s, ay, j) in OK:
        if j == 0:
            ad_ = f"{ad}|s{s}|{ay}"
            D[ad_ + "|ok"] = np.stack([OK[(on, ad, s, ay, jj)] for jj in range(a.n)])
            D[ad_ + "|ilk_tepe"] = ST[(on, ad, s, ay, 0)]["ilk_tepe"]
            D[ad_ + "|tepe_son5"] = ST[(on, ad, s, ay, 0)]["tepe_son5"]
    np.savez_compressed(os.path.join(KOK, a.cikti + "_bolum.npz"), **D)
    with open(os.path.join(KOK, a.cikti + ".csv"), "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(satir[0]))
        w.writeheader()
        w.writerows(satir)
    M = [f"Dayaniklilik puaninin sayisal gurultusu (train/pendubot_gurultu.py): m1 * (1 + j*1e-12), j = 0..{a.n - 1}",
         f"on ek {a.on}; genel = robustness_v2; cev = j>0 olcumlerinde j=0'a gore sonucu degisen bolum orani", ""]
    for ay in a.ayar:
        M.append(f"== {ay} Hz ==" if "+" not in ay else f"== 500 Hz, olcume +8 ms ==")
        M.append(f"{'ag':<14} {'tohum':>5} {'j=0':>6} {'ort':>6} {'std':>6} {'min':>6} {'max':>6} {'cev':>6}")
        for ad in a.ag:
            ss = [r for r in satir if r["ayar"] == ay and r["ag"] == ad]
            for r in ss:
                M.append(f"{ad:<14} {'s' + str(r['tohum']):>5} {r['genel_j0']:6.3f} {r['ort']:6.3f} {r['std']:6.3f} "
                         f"{r['en_kucuk']:6.3f} {r['en_buyuk']:6.3f} {r['cevrilen_bolum']:6.3f}")
            if len(ss) > 1:
                # tohum ortalamasi her j icin; gurultusu = j'ler arasi std
                tm = np.array([np.mean([G[(a.on, ad, r['tohum'], ay, j)] for r in ss]) for j in range(a.n)])
                M.append(f"{ad:<14} {'ort':>5} {tm[0]:6.3f} {tm.mean():6.3f} {tm.std(ddof=1):6.3f} {tm.min():6.3f} "
                         f"{tm.max():6.3f}   <- {len(ss)} tohum ortalamasi")
        M.append("")
    metin = "\n".join(M)
    print(metin)
    with open(os.path.join(KOK, a.cikti + "_ozet.txt"), "w") as f:
        f.write(metin + "\n")


if __name__ == "__main__":
    main()
