"""Rastgele kapili ag (sozlesme v1 JSON). ARM'deki sure agirliga degil kapi sayisina bagli oldugu icin
H4 kesisimini sarmak icin egitim beklemeden kullanilir. Esikler (termometre) sablon agdan kopyalanir.
Kapi turleri 0-15 esit olasilikli (egitilmis 2x128 aglarin dagilimina yakin), baglantilar rastgele.
Kullanim: python gen/random_net.py data/nets/cartpole_G-2x128_k16_tau8_s0.json --widths 16 32 64 --layers 2"""
import argparse, json, math, os
import numpy as np


def main():
    p = argparse.ArgumentParser()
    p.add_argument("template")
    p.add_argument("--widths", type=int, nargs="+", default=[16, 32, 64, 128, 256, 512, 1024])
    p.add_argument("--layers", type=int, default=2)
    p.add_argument("--seed", type=int, default=0)
    p.add_argument("--out", default="data/nets_random")
    a = p.parse_args()
    t = json.load(open(a.template))
    name = os.path.basename(a.template).split("_")[0]
    n_in = t["encoding"]["obs_dim"] * t["encoding"]["thresholds_per_dim"]
    A = t["output"]["num_actions"]
    os.makedirs(a.out, exist_ok=True)
    for w in a.widths:
        rng = np.random.default_rng([a.seed, w, a.layers])
        last = math.ceil(w / A) * A
        dims = [n_in] + [w] * (a.layers - 1) + [last]
        layers = []
        for i in range(a.layers):
            g = np.stack([rng.integers(0, 16, dims[i + 1]), rng.integers(0, dims[i], dims[i + 1]),
                          rng.integers(0, dims[i], dims[i + 1])], 1)
            layers.append({"width": dims[i + 1], "gates": g.tolist()})
        net_id = f"R-{a.layers}x{w}_k{t['encoding']['thresholds_per_dim']}_s{a.seed}"
        out = {"schema_version": 1, "task": t["task"], "net_id": net_id, "encoding": t["encoding"],
               "layers": layers, "output": {"num_actions": A, "group_size": last // A, "tie_break": "lowest_index"},
               "provenance": {"random": True, "seed": a.seed, "template": a.template}}
        path = f"{a.out}/{name}_{net_id}.json"
        json.dump(out, open(path, "w"))
        print(path, dims[1:])


if __name__ == "__main__":
    main()
