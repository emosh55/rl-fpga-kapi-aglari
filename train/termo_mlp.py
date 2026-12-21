"""Tani kontrolu: TERMOMETRE BITLERI uzerinde float MLP (kapi agiyla ayni giris, ayni usta / DAgger / secim / test).
Soru: kapi agi bir gorevde kaliyorsa, sorun girisin kodlanmasi mi (K esikli termometre), kapi agi mi?
  bu MLP de kalirsa -> giris kodlamasi yetmiyor;  bu MLP geciyorsa -> sorun kapi aginda (kapasite / egitim).
Nicemleme yok (float32): kodlamanin verebilecegi en iyinin ust siniri. Disa aktarma yok, yalnizca sonuc dosyasi.
Kullanim: python train/termo_mlp.py CartPoleSwingUp-v0 --hidden 16 --k 16 --seed 0
Cikti: results/termo_mlp_<gorev>_H-<gizli>_k<K>_s<tohum>.json"""
import argparse, json, os, subprocess, time
import numpy as np
import torch
from torch import nn
from collect_thresholds import NAMES, load_expert, expert_probs
import klasik as kl


class TermoMLP(nn.Module):
    def __init__(self, T, hidden, A):
        super().__init__()
        self.register_buffer("T", torch.as_tensor(T, dtype=torch.float32))   # (D, K)
        dims = [T.size] + list(hidden) + [A]
        mods = []
        for i in range(len(dims) - 1):
            mods.append(nn.Linear(dims[i], dims[i + 1]))
            if i < len(dims) - 2:
                mods.append(nn.ReLU())
        self.body = nn.Sequential(*mods)

    def forward(self, x):   # sozlesme: x > t, once boyut sonra esik (collect_thresholds.encode ile ayni)
        return self.body((x[:, :, None] > self.T[None]).flatten(1).float())


def main():
    p = argparse.ArgumentParser()
    p.add_argument("task", choices=list(NAMES))
    p.add_argument("--hidden", default="16")
    p.add_argument("--k", type=int, default=16)
    p.add_argument("--esik", default="", help="'' = yuzdelik esikler, 'u' = esit aralikli (train/esik_duzgun.py)")
    p.add_argument("--seed", type=int, default=0)
    p.add_argument("--rounds", type=int, default=4)
    p.add_argument("--dagger_eps", type=int, default=20)
    p.add_argument("--steps", type=int, default=5000)
    p.add_argument("--lr", type=float, default=0.003)
    p.add_argument("--batch", type=int, default=256)
    p.add_argument("--device", default="cuda")
    p.add_argument("--n_sel", type=int, default=100)
    a = p.parse_args()
    torch.manual_seed(a.seed)
    np.random.seed(a.seed)
    name = NAMES[a.task]
    t0 = time.time()
    hidden = [int(h) for h in a.hidden.split(",") if h.strip()]
    T = np.asarray(json.load(open(f"data/thresholds_{name}_k{a.k}{a.esik}.json"))["thresholds"], dtype=np.float32)
    D0 = np.load(f"data/states/{name}_expert_s0.npz")
    X, P = D0["X"].astype(np.float32), D0["P"].astype(np.float32)
    ref = json.load(open(f"results/expert_{name}_s0.json"))
    norm_score = lambda r: (r - ref["R_rastgele"]) / (ref["R_usta"] - ref["R_rastgele"])
    model, vnorm = load_expert(a.task, 0)
    net = TermoMLP(T, hidden, P.shape[1]).to(a.device)
    net_id = f"H-{'x'.join(map(str, hidden))}_k{a.k}{a.esik}_s{a.seed}"
    sel, test = kl.SEL_SEEDS[:a.n_sel], kl.TEST_SEEDS[:a.n_sel]
    hist, best = [], (-np.inf, None, None)
    for rnd in range(a.rounds + 1):
        if rnd > 0:
            seeds = [1000 + 100 * rnd + i for i in range(a.dagger_eps)]
            _, Xn = kl.play_batch(a.task, seeds, lambda S: kl.act(net, S, a.device), record=True)
            X = np.concatenate([X, Xn.astype(np.float32)])
            P = np.concatenate([P, expert_probs(model, vnorm, Xn).astype(np.float32)])
        loss = kl.train(net, X, P, a.steps, a.lr, a.batch, a.device, a.seed * 1000 + rnd)
        r_sel = kl.play_batch(a.task, sel, lambda S: kl.act(net, S, a.device)).mean()
        hist.append({"tur": rnd, "veri": len(X), "kayip": round(loss, 4), "secim": float(r_sel),
                     "secim_norm": round(norm_score(r_sel), 4)})
        print(hist[-1], flush=True)
        if r_sel > best[0]:
            best = (r_sel, rnd, {k: v.clone() for k, v in net.state_dict().items()})
    net.load_state_dict(best[2])
    r_test = kl.play_batch(a.task, test, lambda S: kl.act(net, S, a.device))
    commit = subprocess.run(["git", "rev-parse", "--short", "HEAD"], capture_output=True, text=True).stdout.strip() or "yok"
    out = {"task": a.task, "net_id": net_id, "commit": commit, "args": vars(a), "giris_bit": int(T.size),
           "secilen_tur": best[1], "test_R": float(r_test.mean()), "test_norm": round(norm_score(r_test.mean()), 4),
           "turlar": hist, "sure_dk": round((time.time() - t0) / 60, 1)}
    with open(f"results/termo_mlp_{name}_{net_id}.json", "w") as f:
        json.dump(out, f, indent=2)
    print(json.dumps({k: v for k, v in out.items() if k != "turlar"}, indent=2))


if __name__ == "__main__":
    main()
