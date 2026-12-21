"""E4: Kapi agi pilotu. Davranis klonlama + DAgger, oyun puanina gore model secimi, son test."""
import argparse, json, math, os, subprocess, time
import numpy as np
import gymnasium as gym
import torch
from difflogic import LogicLayer, GroupSum
from collect_thresholds import NAMES, load_expert, expert_probs, encode

SEL_SEEDS = list(range(10000, 10100))   # model secimi kumesi
TEST_SEEDS = list(range(20000, 20100))  # son test kumesi: yalnizca en sonda bir kez


def build_net(n_in, layers, width, n_act, tau, device):
    impl = "cuda" if device == "cuda" else "python"
    last = math.ceil(width / n_act) * n_act  # son katman eylem sayisina tam bolunmeli (Acrobot: 129)
    dims = [n_in] + [width] * (layers - 1) + [last]
    mods = [LogicLayer(dims[i], dims[i + 1], device=device, implementation=impl) for i in range(layers)]
    return torch.nn.Sequential(*mods, GroupSum(k=n_act, tau=tau, device=device))


def act(net, X, T, device, soft=False):
    """Durumlar -> eylemler. soft=False: ayrik ag (eval). Esitlikte en kucuk indeks (sozlesme)."""
    net.train(soft)
    with torch.no_grad():
        bits = torch.as_tensor(encode(X, T), dtype=torch.float32, device=device)
        scores = net(bits).float().cpu().numpy()
    net.train(True)
    return np.argmax(scores, axis=1)


def play_batch(task, seeds, policy, record=False):
    """Bolumleri ayni anda oynatir. policy: (N, boyut) -> (N,) eylem. Toplam odulleri (ve durumlari) dondurur."""
    envs = [gym.make(task) for _ in seeds]
    obs = [e.reset(seed=s)[0] for e, s in zip(envs, seeds)]
    alive = list(range(len(seeds)))
    R = np.zeros(len(seeds))
    visited = []
    while alive:
        X = np.stack([obs[i] for i in alive]).astype(np.float32)
        if record:
            visited.append(X)
        A = policy(X)
        nxt = []
        for i, a in zip(alive, A):
            obs[i], r, term, trunc, _ = envs[i].step(int(a))
            R[i] += r
            if not (term or trunc):
                nxt.append(i)
        alive = nxt
    return (R, np.concatenate(visited)) if record else R


def train(net, Xb, P, steps, lr, batch, device, seed):
    g = torch.Generator().manual_seed(seed)
    opt = torch.optim.Adam(net.parameters(), lr=lr)
    bits = torch.as_tensor(Xb, dtype=torch.float32, device=device)
    tgt = torch.as_tensor(P, dtype=torch.float32, device=device)
    net.train()
    for _ in range(steps):
        idx = torch.randint(0, len(bits), (batch,), generator=g).to(device)
        loss = -(tgt[idx] * torch.log_softmax(net(bits[idx]), dim=1)).sum(1).mean()  # yumusak etiketli capraz entropi
        opt.zero_grad()
        loss.backward()
        opt.step()
    return float(loss)


def snapshot(net):
    """Agirliklar ve baglanti indeksleri (indeksler state_dict'te yok, ayrica saklanmali)."""
    layers = [m for m in net if isinstance(m, LogicLayer)]
    return [(m.weights.detach().clone(), m.indices[0].clone(), m.indices[1].clone()) for m in layers]


def restore(net, snap):
    layers = [m for m in net if isinstance(m, LogicLayer)]
    for m, (w, a, b) in zip(layers, snap):
        m.weights.data.copy_(w)
        m.indices = (a, b)


def export_contract(path, task, net_id, T, net, n_act, prov):
    layers = [m for m in net if isinstance(m, LogicLayer)]
    out = {
        "schema_version": 1, "task": task, "net_id": net_id,
        "encoding": {"obs_dim": int(T.shape[0]), "thresholds_per_dim": int(T.shape[1]),
                     "thresholds": T.tolist()},
        "layers": [{"width": m.out_dim,
                    "gates": np.stack([m.weights.argmax(-1).cpu().numpy(), m.indices[0].cpu().numpy(),
                                       m.indices[1].cpu().numpy()], 1).tolist()} for m in layers],
        "output": {"num_actions": n_act, "group_size": layers[-1].out_dim // n_act, "tie_break": "lowest_index"},
        "provenance": prov,
    }
    with open(path, "w") as f:
        json.dump(out, f)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("task", choices=list(NAMES))
    p.add_argument("--expert_seed", type=int, default=0)
    p.add_argument("--seed", type=int, default=0, help="agin tohumu (baglantilar ve egitim)")
    p.add_argument("--layers", type=int, default=2)
    p.add_argument("--width", type=int, default=128)
    p.add_argument("--k", type=int, default=16, help="boyut basina esik")
    p.add_argument("--esik", default="", help="esik dosyasi eki: '' = yuzdelik (varsayilan), 'u' = esit aralikli (train/esik_duzgun.py)")
    p.add_argument("--tau", type=float, default=8)
    p.add_argument("--rounds", type=int, default=4, help="DAgger tur sayisi")
    p.add_argument("--dagger_eps", type=int, default=20, help="turda ogrencinin oynadigi bolum")
    p.add_argument("--steps", type=int, default=5000, help="turda egitim adimi")
    p.add_argument("--lr", type=float, default=0.01)
    p.add_argument("--batch", type=int, default=256)
    p.add_argument("--device", default="cuda")
    p.add_argument("--n_sel", type=int, default=100, help="(yalnizca hizli deneme icin kucultulur)")
    a = p.parse_args()

    torch.manual_seed(a.seed)
    np.random.seed(a.seed)
    name = NAMES[a.task]
    t0 = time.time()
    T = np.asarray(json.load(open(f"data/thresholds_{name}_k{a.k}{a.esik}.json"))["thresholds"], dtype=np.float32)
    D = np.load(f"data/states/{name}_expert_s{a.expert_seed}.npz")
    X, P = D["X"], D["P"]
    ref = json.load(open(f"results/expert_{name}_s{a.expert_seed}.json"))
    norm_score = lambda r: (r - ref["R_rastgele"]) / (ref["R_usta"] - ref["R_rastgele"])
    model, vnorm = load_expert(a.task, a.expert_seed)
    n_act = P.shape[1]
    sel_seeds, test_seeds = SEL_SEEDS[:a.n_sel], TEST_SEEDS[:a.n_sel]

    net = build_net(T.size, a.layers, a.width, n_act, a.tau, a.device)
    net_id = f"G-{a.layers}x{a.width}_k{a.k}{a.esik}_tau{a.tau:g}_s{a.seed}"
    if a.steps != 5000:   # varsayilan disi egitim butcesi ayri ad alir (tau_sec.py bunlari secime katmaz)
        net_id += f"_st{a.steps}"
    if a.lr != 0.01:      # varsayilan disi ogrenme orani da ayri ad alir (eski sonuclarin uzerine yazilmasin)
        net_id += f"_lr{a.lr:g}"
    hist, best = [], (-np.inf, None, None)
    for rnd in range(a.rounds + 1):  # tur 0 = davranis klonlama
        if rnd > 0:
            # Ogrenci (ayrik) egitim tohumlariyla oynar; gezdigi durumlar ustaya etiketletilir.
            seeds = [1000 + 100 * rnd + i for i in range(a.dagger_eps)]
            _, Xn = play_batch(a.task, seeds, lambda S: act(net, S, T, a.device), record=True)
            X = np.concatenate([X, Xn])
            P = np.concatenate([P, expert_probs(model, vnorm, Xn).astype(np.float32)])
        loss = train(net, encode(X, T), P, a.steps, a.lr, a.batch, a.device, a.seed * 1000 + rnd)
        r_disc = play_batch(a.task, sel_seeds, lambda S: act(net, S, T, a.device)).mean()
        r_soft = play_batch(a.task, sel_seeds, lambda S: act(net, S, T, a.device, soft=True)).mean()
        hist.append({"tur": rnd, "veri": len(X), "kayip": round(loss, 4), "secim_ayrik": float(r_disc),
                     "secim_yumusak": float(r_soft), "secim_ayrik_norm": round(norm_score(r_disc), 4)})
        print(hist[-1], flush=True)
        if r_disc > best[0]:  # secim egitim kaybina degil, ayrik agin oyun puanina gore
            best = (r_disc, rnd, snapshot(net))

    restore(net, best[2])
    r_test = play_batch(a.task, test_seeds, lambda S: act(net, S, T, a.device))
    commit = subprocess.run(["git", "rev-parse", "--short", "HEAD"], capture_output=True, text=True).stdout.strip() or "yok"
    out = {"task": a.task, "net_id": net_id, "commit": commit, "args": vars(a),
           "secilen_tur": best[1], "test_R": float(r_test.mean()), "test_R_std": float(r_test.std()),
           "test_norm": round(norm_score(r_test.mean()), 4), "esik_090_gecti": bool(norm_score(r_test.mean()) >= 0.90),
           "bc_secim_norm": hist[0]["secim_ayrik_norm"], "turlar": hist, "sure_dk": round((time.time() - t0) / 60, 1)}
    os.makedirs("data/nets", exist_ok=True)
    export_contract(f"data/nets/{name}_{net_id}.json", a.task, net_id, T, net, n_act,
                    {"commit": commit, "seed": a.seed, "difflogic_version": "0.1.0 (yamali)", "tau": a.tau,
                     "secilen_tur": best[1]})
    with open(f"results/pilot_{name}_{net_id}.json", "w") as f:
        json.dump(out, f, indent=2)
    with open("results/log.md", "a") as f:
        f.write(f"- {time.strftime('%Y-%m-%d')} pilot {a.task} {net_id}: test norm {out['test_norm']} "
                f"(BC secim {out['bc_secim_norm']}, secilen tur {best[1]}) ({commit})\n")
    print(json.dumps({k: v for k, v in out.items() if k != "turlar"}, indent=2))


if __name__ == "__main__":
    main()
