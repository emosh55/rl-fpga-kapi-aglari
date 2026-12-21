"""Pendubot gurbuz egitim ozeti (train/pendubot_gurbuz.sh): nominal ortamda egitilen (pendubot_t6) ile rastgele bozulmali
ortamda egitilen (pendubot_t6r, train/pendubot_dr.py) usta ve ogrencileri karsilastirir.
1. Dayaniklilik puanlari (yarisma robustness_v2): results/pendubot_saglam.csv ve results/pendubot_saglam_t6r.csv.
2. Iki ortamda test puani, ayni 100 test tohumu (20000-20099):
   nominal ortam (PendubotT6-v0): normalize = (R - R_rastgele) / (R_usta - R_rastgele), nominal ustanin degerleriyle;
   bozulmali ortam (PendubotT6R-v0): ayni formul, gurbuz ustanin bozulmali ortamdaki degerleriyle (results/expert_pendubot_t6r_s0.json).
Kullanim: python train/pendubot_gurbuz_ozet.py [--is 8] [--tohum 0 1 2 3 4] [--aglar usta K-64_b8_m ...]
  [--cikti results/pendubot_gurbuz_ozet.txt]"""
import argparse, collections, csv, json, os, sys
from multiprocessing import Pool
import numpy as np
import gymnasium as gym

KOK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
sys.path.insert(0, os.path.join(KOK, "train"))
sys.path.insert(0, os.path.join(KOK, "gen"))
import pendubot  # noqa: F401
import pendubot_dr  # noqa: F401
from pendubot_saglam import politika_yukle, OLCUTLER

AGLAR = ["usta", "K-64_b8_m", "K-32x32_b8_m", "K-64x64_b8_m", "K-64_b0"]
TEST = list(range(20000, 20100))


def oyna(task, pol):
    """Butun test bolumleri birlikte (sabit 1000 adim, erken bitis yok); toplam oduller."""
    envs = [gym.make(task) for _ in TEST]
    obs = np.stack([e.reset(seed=s)[0] for e, s in zip(envs, TEST)])
    R = np.zeros(len(envs))
    for _ in range(1000):
        a = np.asarray(pol(obs.astype(np.float32)))
        for i, e in enumerate(envs):
            obs[i], r, _, _, _ = e.step(int(a[i]))
            R[i] += r
    return R


def is_(arg):
    on, ad, tohum = arg
    os.environ["OMP_NUM_THREADS"] = "1"
    pol = politika_yukle(ad, tohum, on)
    return on, ad, tohum, float(oyna("PendubotT6-v0", pol).mean()), float(oyna("PendubotT6R-v0", pol).mean())


def main():
    pa = argparse.ArgumentParser()
    pa.add_argument("--is", dest="n_is", type=int, default=8)
    pa.add_argument("--tohum", type=int, nargs="+", default=[0, 1, 2, 3, 4])
    pa.add_argument("--aglar", nargs="+", default=AGLAR)
    pa.add_argument("--cikti", default="results/pendubot_gurbuz_ozet.txt")
    a = pa.parse_args()
    en = json.load(open(os.path.join(KOK, "results", "expert_pendubot_t6_s0.json")))
    er = json.load(open(os.path.join(KOK, "results", "expert_pendubot_t6r_s0.json")))
    nn = lambda R: (R - en["R_rastgele"]) / (en["R_usta"] - en["R_rastgele"])
    nr = lambda R: (R - er["R_rastgele"]) / (er["R_usta"] - er["R_rastgele"])
    var = lambda on, ad, s: ad == "usta" or os.path.exists(os.path.join(KOK, "data", "klasik", f"{on}_{ad}_s{s}.json"))
    isler = [(on, ad, s) for on in ("pendubot_t6", "pendubot_t6r") for ad in a.aglar
             for s in ([0] if ad == "usta" else a.tohum) if var(on, ad, s)]   # yalnizca gurbuz egitilen boyutlar atlanir
    with Pool(a.n_is) as h:
        oyun = h.map(is_, isler)
    g = collections.defaultdict(list)
    for on, ad, s, Rn, Rr in oyun:
        g[(on, ad)].append((nn(Rn), nr(Rr)))
    y = ["Pendubot gurbuz egitim ozeti (train/pendubot_gurbuz_ozet.py)",
         "egitim: nominal = PendubotT6-v0, bozulmali = PendubotT6R-v0 (train/pendubot_dr.py); usta tek, ogrenciler tohum ortalamasi",
         f"gurbuz usta bozulmali ortamda R {er['R_usta']:.1f} (rastgele {er['R_rastgele']:.1f}); nominal usta nominal ortamda "
         f"R {en['R_usta']:.1f} (rastgele {en['R_rastgele']:.1f})", ""]
    y.append("1. Test puani, 100 test tohumu (normalize; nominal ortam nominal ustaya, bozulmali ortam gurbuz ustaya gore)")
    y.append(f"{'ag':<14} {'egitim':<10} {'nominal ortam':>14} {'0.90 gecen':>11} {'bozulmali ortam':>16}")
    for ad in a.aglar:
        for on, ad_on in (("pendubot_t6", "nominal"), ("pendubot_t6r", "bozulmali")):
            v = g.get((on, ad))
            if v:
                y.append(f"{ad:<14} {ad_on:<10} {np.mean([x[0] for x in v]):14.3f} {sum(x[0] >= .9 for x in v):>8}/{len(v):<2} "
                         f"{np.mean([x[1] for x in v]):16.3f}")
    y.append("")
    for hz in (100, 500):
        y.append(f"2. Yarisma dayaniklilik puani, {hz} Hz (tohum ortalamasi)")
        y.append(f"{'ag':<14} {'egitim':<10} " + " ".join(f"{o[:9]:>9}" for o in OLCUTLER) + f" {'genel':>7}")
        for ad in a.aglar:
            for dosya, ad_on in (("pendubot_saglam.csv", "nominal"), ("pendubot_saglam_t6r.csv", "bozulmali")):
                yol = os.path.join(KOK, "results", dosya)
                if not os.path.exists(yol):
                    continue
                v = [r for r in csv.DictReader(open(yol)) if r["ag_turu"] == ad and int(r["hz"]) == hz
                     and (ad == "usta" or int(r["tohum"]) in a.tohum)]
                if v:
                    y.append(f"{ad:<14} {ad_on:<10} " + " ".join(f"{np.mean([float(r[o]) for r in v]):9.3f}" for o in OLCUTLER)
                             + f" {np.mean([float(r['genel']) for r in v]):7.3f}")
        y.append("")
    y.append("Lider tablosu (robustness_v2, genel): AR-EAPO .913, EvolSAC .786, History SAC .770, TVLQR .767, "
             "iLQR MPC .674, MC-PILCO .614, iLQR Riccati .255")
    metin = "\n".join(y)
    print(metin)
    with open(os.path.join(KOK, a.cikti), "w") as f:
        f.write(metin + "\n")


if __name__ == "__main__":
    main()
