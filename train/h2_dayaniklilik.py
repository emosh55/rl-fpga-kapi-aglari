"""H2 dayaniklilik (proje rehberi): gozlem gurultusu ve fizik parametresi kaymasi altinda kapi aglari ve PPO ustasi.
Kapi aglari gen/ref.py ile (sozlesme JSON'u) oynatilir; usta yalnizca --usta ile ve data/experts varsa (GPU makinesi).
Tohumlar 30000-30099: secim (10000-) ve test (20000-) kumelerinden ayri. Her kosulda tum modeller ayni tohumlari ve
ayni gurultu dizisini gorur (gurultu [bolum, adim, boyut] olarak onceden cekilir).
Gurultu: ajanin gordugu gozleme N(0, (alfa * olcek_d)^2) eklenir, fizik etkilenmez; olcek_d = esik araligi
T[d,15] - T[d,0] (esikler ustanin gezdigi durumlarin dagilimindan secilmisti).
Kayma: CartPole direk uzunlugu, direk kutlesi, itme kuvveti; Acrobot 2. kol kutlesi, 1. kol uzunlugu (carpanla).
Normalize puan, nominal usta ve rastgele puanlarla (results/expert_*.json) hesaplanir.
Kullanim: python train/h2_dayaniklilik.py [--usta] [--tohum 0 1 2 3 4] [--bolum 100]
Cikti: results/h2_dayaniklilik.csv ve ekrana ozet tablo (boyut basina tohum ortalamasi)."""
import argparse, csv, glob, json, os, sys, time
import numpy as np
import gymnasium as gym
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "gen"))
import ref

SEEDS = list(range(30000, 30100))
# boyut, varsayilan tau; results/tau_secimi.txt varsa oradaki tau kullanilir
NETS = {"CartPole-v1": [(32, 3), (64, 3), (128, 2), (512, 16), (1024, 23)],
        "Acrobot-v1": [(48, 3), (64, 2), (128, 2), (512, 13), (1024, 18)]}
NOISE = [0.05, 0.1, 0.2, 0.3]
SHIFT = {"CartPole-v1": [("length", 0.5), ("length", 2.0), ("masspole", 3.0), ("force_mag", 0.6)],
         "Acrobot-v1": [("LINK_MASS_2", 0.5), ("LINK_MASS_2", 1.5), ("LINK_LENGTH_1", 0.8), ("LINK_LENGTH_1", 1.2)]}


def make_env(task, shift):
    env = gym.make(task)
    u = env.unwrapped
    if shift:
        p, f = shift
        setattr(u, p, getattr(u, p) * f)
        if task == "CartPole-v1":   # turetilmis buyuklukler
            u.total_mass = u.masspole + u.masscart
            u.polemass_length = u.masspole * u.length
    return env


def play(task, policy, cond, noise, D):
    """cond: ('temel',), ('gurultu', alfa), ('kayma', param, carpan). Bolum odulleri (len(SEEDS),)."""
    shift = (cond[1], cond[2]) if cond[0] == "kayma" else None
    envs = [make_env(task, shift) for _ in SEEDS]
    obs = np.stack([e.reset(seed=s)[0] for e, s in zip(envs, SEEDS)]).astype(np.float64)
    R = np.zeros(len(SEEDS))
    alive = np.arange(len(SEEDS))
    t = 0
    while len(alive):
        o = obs[alive]
        if cond[0] == "gurultu":
            o = o + noise[alive, min(t, noise.shape[1] - 1)]
        a = policy(o)
        keep = []
        for j, i in enumerate(alive):
            ob, r, term, trunc, _ = envs[i].step(int(a[j]))
            obs[i] = ob
            R[i] += r
            if not (term or trunc):
                keep.append(i)
        alive = np.array(keep, dtype=int)
        t += 1
    return R


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--usta", action="store_true", help="PPO ustasini da degerlendir (data/experts gerekir)")
    p.add_argument("--tohum", type=int, nargs="+", default=[0, 1, 2, 3, 4])
    p.add_argument("--gorev", nargs="+", default=list(NETS))
    a = p.parse_args()
    rows = []
    t0 = time.time()
    for task in a.gorev:
        name = ref.NAMES[task]
        e = json.load(open(f"results/expert_{name}_s0.json"))
        norm = lambda r: (r - e["R_rastgele"]) / (e["R_usta"] - e["R_rastgele"])
        models = []
        secim = {}   # train/tau_sec.py'nin secimi varsa onu kullan (secim kumesine gore, test kullanilmadan)
        if os.path.exists("results/tau_secimi.txt"):
            for line in open("results/tau_secimi.txt"):
                tk, _, w, tau = line.split()
                secim[(tk, int(w))] = float(tau)
        for w, tau in NETS[task]:
            tau = secim.get((task, w), tau)
            for s in a.tohum:
                f = f"data/nets/{name}_G-2x{w}_k16_tau{tau:g}_s{s}.json"
                if os.path.exists(f):
                    net = ref.load_net(f)
                    models.append((net["net_id"], w, tau, s, (lambda n: lambda X: ref.act(n, X))(net)))
                else:
                    print("yok, atlandi:", f)
        if a.usta:
            sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
            from collect_thresholds import load_expert, expert_probs
            model, vn = load_expert(task, 0)
            models.append(("usta", 0, 0, 0, lambda X: expert_probs(model, vn, X.astype(np.float32)).argmax(1)))
        T = ref.load_net(glob.glob(f"data/nets/{name}_G-*.json")[0])["_T"]
        scale = (T[:, -1] - T[:, 0]).astype(np.float64)
        D = len(scale)
        conds = [("temel",)] + [("gurultu", x) for x in NOISE] + [("kayma", pp, f) for pp, f in SHIFT[task]]
        for ci, cond in enumerate(conds):
            noise = None
            if cond[0] == "gurultu":
                rng = np.random.default_rng(1000 + ci)
                noise = rng.standard_normal((len(SEEDS), 500, D)) * (cond[1] * scale)
            for mid, w, tau, s, pol in models:
                R = play(task, pol, cond, noise, D)
                ks = "_".join(str(c) for c in cond)
                rows.append({"gorev": name, "model": mid, "boyut": w, "tau": tau, "tohum": s, "kosul": ks,
                             "R": round(float(R.mean()), 2), "norm": round(float(norm(R.mean())), 4)})
            print(f"{name} {cond} bitti ({time.time() - t0:.0f} s)", flush=True)
    os.makedirs("results", exist_ok=True)
    out = "results/h2_dayaniklilik.csv"
    with open(out, "w", newline="") as f:
        wr = csv.DictWriter(f, fieldnames=list(rows[0]))
        wr.writeheader()
        wr.writerows(rows)
    print("yazildi:", out)
    ozet(rows)


def ozet(rows):
    import collections
    g = collections.defaultdict(list)
    for r in rows:
        g[(r["gorev"], r["boyut"], r["kosul"])].append(r["norm"])
    kos = list(dict.fromkeys(r["kosul"] for r in rows))
    for gorev in dict.fromkeys(r["gorev"] for r in rows):
        ks = [k for k in kos if any(r["gorev"] == gorev and r["kosul"] == k for r in rows)]
        print(f"\n{gorev}: normalize puan, tohum ortalamasi (boyut 0 = usta)")
        print("boyut  " + " ".join(f"{k[:14]:>14s}" for k in ks))
        for b in sorted({r["boyut"] for r in rows if r["gorev"] == gorev}):
            print(f"{b:<6d} " + " ".join(f"{np.mean(g[(gorev, b, k)]):14.3f}" if g[(gorev, b, k)] else " " * 14
                                         for k in ks))


if __name__ == "__main__":
    main()
