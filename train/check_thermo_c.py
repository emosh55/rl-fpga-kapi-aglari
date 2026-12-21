"""O2: Termometre kodlamasi Python'da ve C'de (sw/thermo.h) ayni bitleri veriyor mu?"""
import json, os, subprocess, sys
import numpy as np
from collect_thresholds import NAMES, encode


def pack(bits):
    """(N, nbit) bool -> (N, kelime) uint32; i. bit, i/32. kelimenin i%32. biti (sozlesme madde 2)."""
    n, nb = bits.shape
    words = np.zeros((n, (nb + 31) // 32), dtype=np.uint64)
    for i in range(nb):
        words[:, i // 32] |= bits[:, i].astype(np.uint64) << np.uint64(i % 32)
    return words.astype(np.uint32)


def edge_cases(T, X):
    """Esige tam esit ve bir ulp alti/ustu degerler: x > t kuralinin sinirini zorlar."""
    rows = []
    for d in range(T.shape[0]):
        for t in T[d]:
            for v in (t, np.nextafter(t, np.float32(-np.inf)), np.nextafter(t, np.float32(np.inf))):
                r = X[0].copy()
                r[d] = v
                rows.append(r)
    return np.asarray(rows, dtype=np.float32)


os.makedirs("build", exist_ok=True)
subprocess.run(["gcc", "-O2", "-std=c99", "-Wall", "-Wextra", "-o", "build/thermo_check", "sw/thermo_check.c"], check=True)
ok = True
for task, name in NAMES.items():
    T = np.asarray(json.load(open(f"data/thresholds_{name}_k16.json"))["thresholds"], dtype=np.float32)
    X = np.load(f"data/states/{name}_expert_s0.npz")["X"].astype(np.float32)
    X = np.concatenate([X, edge_cases(T, X)])
    D, K = T.shape
    txt = f"{len(X)} {D} {K}\n" + " ".join(f"{t:.9g}" for t in T.ravel()) + "\n"
    txt += "\n".join(" ".join(f"{v:.9g}" for v in row) for row in X) + "\n"
    out = subprocess.run(["build/thermo_check"], input=txt, capture_output=True, text=True, check=True).stdout
    c_words = np.array([[int(w, 16) for w in line.split()] for line in out.splitlines()], dtype=np.uint32)
    py_words = pack(encode(X, T))
    bad = int((c_words != py_words).any(1).sum())
    ok &= bad == 0
    print(f"{task}: {len(X)} durum ({len(X) - len(edge_cases(T, X[:1]))} kayitli + {3 * D * K} sinir), "
          f"{py_words.shape[1]} kelime, farkli satir: {bad}")
print("O2 GECTI: Python ve C ayni bitleri veriyor" if ok else "O2 KALDI")
sys.exit(0 if ok else 1)
