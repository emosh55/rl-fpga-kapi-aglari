"""Esit aralikli termometre esikleri (yuzdelik yerine). Swing-up'ta yuzdelik esikler ustanin dik durdugu bolgeye
yigiliyor (cos theta icin 16 esigin 13'u 0.98-1.0 arasinda), sarkaci kaldirma evresi neredeyse gorunmuyor.
Her boyut icin aralik [lo, hi]: fiziksel sinir biliniyorsa o (swing-up: x [-2.4, 2.4], cos ve sin [-1, 1]),
yoksa ustanin durumlarinin %0.5 ve %99.5 yuzdelikleri. Esikler araligin ic noktalari: lo + (hi - lo) * i / (K + 1).
Cikti data/thresholds_<gorev>_k<K>u.json (pilot.py / termo_mlp.py --esik u ile okunur). Egitim verisi degismez.
Karma cesit data/thresholds_<gorev>_k<K>m.json (--esik m): K/2 yuzdelik esik (collect_thresholds kurali, K/2 ic yuzdelik)
+ K/2 esit aralikli esik, sirali. Yuzdelikler dik duruşta ince cozunurlugu, esit araliklilar kaldirma evresini tutar.
Tam aralikli cesit data/thresholds_<gorev>_k<K>t.json (--esik t): u ile ayni, ama fiziksel siniri olmayan boyutlarda
aralik ustanin durumlarinin en kucugu ve en buyugu (yuzdelik yok). Pendubot'ta %0.5-%99.5 yuzdelik hiz araliginin
salinimin bir yonunu disarida biraktigi goruldu (6 Nm omuz hizi esikleri [-2.4, 11.5], durumlar -12'ye iniyor).
Kullanim: python train/esik_duzgun.py swingup 16 32"""
import json, sys
import numpy as np

SINIR = {"swingup": {0: (-2.4, 2.4), 2: (-1.0, 1.0), 3: (-1.0, 1.0)},
         "pendubot": {0: (-1.0, 1.0), 1: (-1.0, 1.0), 2: (-1.0, 1.0), 3: (-1.0, 1.0)},
         "pendubot_t6": {0: (-1.0, 1.0), 1: (-1.0, 1.0), 2: (-1.0, 1.0), 3: (-1.0, 1.0)}}


def main():
    name, ks = sys.argv[1], [int(v) for v in sys.argv[2:]]
    X = np.load(f"data/states/{name}_expert_s0.npz")["X"].astype(np.float64)
    src = json.load(open(f"data/thresholds_{name}_k16.json"))
    for k in ks:
        T = []
        for d in range(X.shape[1]):
            lo, hi = SINIR.get(name, {}).get(d, (np.quantile(X[:, d], 0.005), np.quantile(X[:, d], 0.995)))
            T.append(lo + (hi - lo) * np.arange(1, k + 1) / (k + 1))
        U = np.asarray(T, dtype=np.float32)
        h = k // 2
        Q = np.stack([np.quantile(X[:, d], np.arange(1, h + 1) / (h + 1)) for d in range(X.shape[1])])
        Ub = [lo_hi[0] + (lo_hi[1] - lo_hi[0]) * np.arange(1, k - h + 1) / (k - h + 1) for lo_hi in
              [SINIR.get(name, {}).get(d, (np.quantile(X[:, d], 0.005), np.quantile(X[:, d], 0.995))) for d in range(X.shape[1])]]
        M = np.sort(np.concatenate([Q, np.asarray(Ub)], 1), 1).astype(np.float32)
        Tt = np.asarray([lohi[0] + (lohi[1] - lohi[0]) * np.arange(1, k + 1) / (k + 1) for lohi in
                         [SINIR.get(name, {}).get(d, (X[:, d].min(), X[:, d].max())) for d in range(X.shape[1])]], dtype=np.float32)
        for tur, T, ad in [("u", U, "esit aralikli"), ("m", M, "karma: K/2 yuzdelik + K/2 esit aralikli"),
                           ("t", Tt, "esit aralikli, tam aralik (fiziksel sinir ya da en kucuk-en buyuk)")]:
            with open(f"data/thresholds_{name}_k{k}{tur}.json", "w") as f:
                json.dump({"task": src["task"], "obs_dim": int(X.shape[1]), "thresholds_per_dim": k, "thresholds": T.tolist(),
                           "source": f"{ad} (train/esik_duzgun.py), aralik: fiziksel sinir ya da "
                                     f"{'en kucuk-en buyuk' if tur == 't' else '%0.5-%99.5 yuzdelik'}; durumlar: {src['source']}"},
                          f, indent=1)
            print(f"{name} K={k}{tur}: " + "; ".join(f"boyut {d} [{T[d, 0]:.3f} .. {T[d, -1]:.3f}]" for d in range(len(T))))


if __name__ == "__main__":
    main()
