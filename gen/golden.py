"""Altin test vektorleri (sozlesme madde 9): contract/golden_<gorev>_<net_id>.txt
Durumlar: (1) uzmanin gezdigi gercek durumlar (data/states/..., varsa), (2) esik araligindan rastgele
gozlemler, (3) rastgele kelimeler (gecerli termometre olmayan bitler de: kapilarin hepsini zorlar),
(4) uc durumlar (hepsi 0, hepsi 1). Kullanim: python gen/golden.py data/nets/<dosya>.json [--n 1000]"""
import argparse, os, subprocess, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ref


def commit():
    try:
        return subprocess.check_output(["git", "rev-parse", "--short", "HEAD"], text=True).strip()
    except Exception:
        return "?"


def make_words(net, n, seed):
    rng = np.random.default_rng(seed)
    D = net["encoding"]["obs_dim"]
    W, B = ref.n_words(net), ref.n_bits(net)
    parts, src = [], []
    name = ref.NAMES[net["task"]]
    p = f"data/states/{name}_expert_s0.npz"
    n_real = n // 2 if os.path.exists(p) else 0
    if n_real:
        X = np.load(p)["X"].astype(np.float32)
        parts.append(ref.bits_to_words(ref.encode_bits(net, X[rng.choice(len(X), n_real, replace=False)])))
        src.append(f"{n_real} gercek durum ({p})")
    n_obs = (n - n_real) // 2
    T = net["_T"]
    span = T.max(1) - T.min(1)
    lo, hi = T.min(1) - 0.1 * span, T.max(1) + 0.1 * span
    X = (lo + (hi - lo) * rng.random((n_obs, D))).astype(np.float32)
    parts.append(ref.bits_to_words(ref.encode_bits(net, X)))
    src.append(f"{n_obs} esik araligindan rastgele gozlem")
    n_rand = n - n_real - n_obs - 2
    mask = np.uint32((1 << (B - 32 * (W - 1))) - 1) if B % 32 else np.uint32(0xFFFFFFFF)
    R = rng.integers(0, 2**32, size=(n_rand, W), dtype=np.uint64).astype(np.uint32)
    R[:, -1] &= mask
    parts.append(R)
    src.append(f"{n_rand} rastgele kelime")
    E = np.zeros((2, W), dtype=np.uint32)
    E[1, :] = 0xFFFFFFFF
    E[1, -1] = mask
    parts.append(E)
    src.append("2 uc durum")
    return np.concatenate(parts), src


def main():
    p = argparse.ArgumentParser()
    p.add_argument("net")
    p.add_argument("--n", type=int, default=1000)
    p.add_argument("--seed", type=int, default=0)
    a = p.parse_args()
    net = ref.load_net(a.net)
    words, src = make_words(net, a.n, a.seed)
    scores, acts = ref.eval_words(net, words)
    name = ref.NAMES[net["task"]]
    out = f"contract/golden_{name}_{net['net_id']}.txt"
    with open(out, "w") as f:
        f.write(f"# net_id {net['net_id']} gorev {net['task']} commit {commit()} | {'; '.join(src)}\n")
        for w, s, y in zip(words, scores, acts):
            f.write(" ".join(f"{x:08x}" for x in w) + " | " + " ".join(str(x) for x in s) + f" | {y}\n")
    ties = int((scores.max(1) == np.sort(scores, 1)[:, -2]).sum()) if scores.shape[1] > 1 else 0
    print(f"{out}: {len(words)} satir, eylem dagilimi {np.bincount(acts, minlength=scores.shape[1]).tolist()}, "
          f"esitlik {ties}")


if __name__ == "__main__":
    main()
