"""Swing-up: hangi gozlem boyutu ince cozunurluk istiyor? Esit aralikli termometre, boyut basina farkli K.
Dosya bicimi (D, K) sabit oldugu icin kaba boyutlarin K=16 esikleri K/16 kez tekrarlanir (ayni bitin kopyalari; bilgi
eklemez, float MLP icin zararsiz). Cikti (K = 128):
  data/thresholds_<gorev>_k128b<d>.json  yalnizca boyut d ince (128 esik), digerleri kaba (16 esik)
  data/thresholds_<gorev>_k128h<d>.json  boyut d kaba, digerleri ince
Kaynak: data/thresholds_<gorev>_k16u.json ve _k128u.json (train/esik_duzgun.py). Yalnizca tani icin (termo_mlp.py --esik b0 ...).
Kullanim: python train/esik_boyut.py swingup 128"""
import json, sys
import numpy as np


def main():
    name, k = sys.argv[1], int(sys.argv[2])
    kaba = np.asarray(json.load(open(f"data/thresholds_{name}_k16u.json"))["thresholds"], dtype=np.float32)
    src = json.load(open(f"data/thresholds_{name}_k{k}u.json"))
    ince = np.asarray(src["thresholds"], dtype=np.float32)
    assert k % 16 == 0 and ince.shape == (kaba.shape[0], k)
    kaba_k = np.repeat(kaba, k // 16, axis=1)
    D = kaba.shape[0]
    for d in range(D):
        for tur, T in [("b", np.where(np.arange(D)[:, None] == d, ince, kaba_k)),
                       ("h", np.where(np.arange(D)[:, None] == d, kaba_k, ince))]:
            with open(f"data/thresholds_{name}_k{k}{tur}{d}.json", "w") as f:
                json.dump({"task": src["task"], "obs_dim": D, "thresholds_per_dim": k, "thresholds": T.tolist(),
                           "source": f"tani (train/esik_boyut.py): {'yalnizca' if tur == 'b' else 'disinda hepsi'} boyut {d} "
                                     f"ince (K={k} esit aralikli), digerleri K=16 esit aralikli tekrarli"}, f, indent=1)
    print(f"{name}: K={k} b0-b{D - 1} ve h0-h{D - 1} yazildi")


if __name__ == "__main__":
    main()
