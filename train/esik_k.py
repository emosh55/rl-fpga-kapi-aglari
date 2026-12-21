"""Termometre esiklerini baska K icin, ustanin AYNI durumlarindan uretir (collect_thresholds.py ile ayni yuzdelik kurali).
collect_thresholds.py'yi yeniden calistirmaz; boylece data/states/*.npz (egitim verisi) degismez.
Once K=16'yi yeniden hesaplayip mevcut data/thresholds_*_k16.json ile birebir ayni oldugunu dogrular.
Kullanim: python train/esik_k.py 4 8 32            (uc eski gorev)
          python train/esik_k.py 32 64 --gorev swingup"""
import json, sys
import numpy as np

NAMES = {"CartPole-v1": "cartpole", "Acrobot-v1": "acrobot", "LunarLander-v3": "lunarlander",
         "CartPoleSwingUp-v0": "swingup", "Pendubot-v0": "pendubot", "PendubotT6-v0": "pendubot_t6"}


def esik(X, k):
    q = np.arange(1, k + 1) / (k + 1)  # collect_thresholds.py ile ayni: k ic yuzdelik
    return np.stack([np.quantile(X[:, d], q) for d in range(X.shape[1])]).astype(np.float32)


def main():
    arg = sys.argv[1:]
    secili = {"cartpole", "acrobot", "lunarlander"}
    if "--gorev" in arg:
        i = arg.index("--gorev"); secili = set(arg[i + 1].split(",")); arg = arg[:i] + arg[i + 2:]
    ks = [int(v) for v in arg]
    for task, name in NAMES.items():
        if name not in secili:
            continue
        X = np.load(f"data/states/{name}_expert_s0.npz")["X"]
        ref = json.load(open(f"data/thresholds_{name}_k16.json"))
        if not np.array_equal(esik(X, 16), np.asarray(ref["thresholds"], dtype=np.float32)):
            sys.exit(f"HATA: {name} K=16 yeniden hesaplaninca mevcut dosyayla ayni degil; durum dosyasi degismis olabilir")
        for k in ks:
            T = esik(X, k)
            with open(f"data/thresholds_{name}_k{k}.json", "w") as f:
                json.dump({"task": task, "obs_dim": int(X.shape[1]), "thresholds_per_dim": k, "thresholds": T.tolist(),
                           "source": f"{ref['source']} (train/esik_k.py, ayni durumlar)"}, f, indent=1)
            print(f"{name} K={k}: {T.shape[0]}x{T.shape[1]} esik, {T.size} bit, W={(T.size + 31) // 32}")


if __name__ == "__main__":
    main()
