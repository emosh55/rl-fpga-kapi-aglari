"""Swing-up on denemesi 3: PPO uzmanindan BC + DAgger ile dogrusal ve kucuk MLP ogrenciler (float); test tohumlari 20000-20099.
Kullanim: python train/swingup_dagger.py KLASOR (swingup_ppo.py ciktisi)."""
import os, sys, time, numpy as np, torch
from torch import nn
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import swingup as sw
from stable_baselines3 import PPO
from stable_baselines3.common.vec_env import VecNormalize, DummyVecEnv
import gymnasium as gym
P = sys.argv[1]
torch.set_num_threads(4)
m = PPO.load(P + "/ppo_swing", device="cpu")
vn = VecNormalize.load(P + "/ppo_swing_vn.pkl", DummyVecEnv([lambda: gym.make("CartPoleSwingUp-v0")]))
vn.training = False
def expert(O):
    return m.predict(vn.normalize_obs(O), deterministic=True)[0].astype(int)
def test_seeds_S(seeds):
    S = []
    for s in seeds:
        e = sw.CartPoleSwingUp(); e.reset(seed=s); S.append(e.state)
    return np.array(S)
ST, SS = test_seeds_S(range(20000, 20100)), test_seeds_S(range(10000, 10100))
def roll(pol, S, keep=False):
    n = len(S); R = np.zeros(n); alive = np.ones(n, bool); Os = []; up = np.zeros(n)
    for t in range(sw.T_MAX):
        O = sw.obs_batch(S)
        if keep: Os.append(O[alive])
        S, term = sw.step_batch(S, pol(O)); alive &= ~term
        R += np.where(alive, (1 + np.cos(S[:, 2])) / 2, 0)
        if t >= 300: up += alive & (np.cos(S[:, 2]) > 0.95)
    return R, up / 200, (np.concatenate(Os) if keep else None)
Re, Ue, _ = roll(expert, ST); Rr, _, _ = roll(lambda O: np.random.default_rng(0).integers(0, 2, len(O)), ST)
print(f"uzman test R {Re.mean():.1f} (son 200 adimda dik orani {Ue.mean():.2f}); rastgele R {Rr.mean():.1f}", flush=True)
norm = lambda R: (R.mean() - Rr.mean()) / (Re.mean() - Rr.mean())
rng = np.random.default_rng(0)
_, _, O0 = roll(expert, sw.reset_batch(rng, 64), keep=True)
mu, sd = O0.mean(0), O0.std(0) + 1e-6
def net(h):
    L, d = [], 5
    for k in h: L += [nn.Linear(d, k), nn.ReLU()]; d = k
    return nn.Sequential(*L, nn.Linear(d, 2))
for h in [(), (8,), (16,), (16, 16), (32, 32), (64, 64)]:
    torch.manual_seed(0); f = net(h); opt = torch.optim.Adam(f.parameters(), 3e-3)
    pol = lambda O: f(torch.tensor((O - mu) / sd, dtype=torch.float32)).argmax(1).numpy()
    X, Y = O0, expert(O0); best = (-1, None); t0 = time.time()
    for r in range(8):
        Xt, Yt = torch.tensor((X - mu) / sd, dtype=torch.float32), torch.tensor(Y)
        for ep in range(30):
            perm = torch.randperm(len(Xt))
            for i in range(0, len(Xt), 1024):
                b = perm[i:i + 1024]; opt.zero_grad(); nn.functional.cross_entropy(f(Xt[b]), Yt[b]).backward(); opt.step()
        with torch.no_grad():
            Rs, _, _ = roll(pol, SS.copy())
            if Rs.mean() > best[0]: best = (Rs.mean(), {k: v.clone() for k, v in f.state_dict().items()}, r)
            _, _, On = roll(pol, sw.reset_batch(rng, 32), keep=True)
        X = np.concatenate([X, On]); Y = np.concatenate([Y, expert(On)])
    f.load_state_dict(best[1])
    with torch.no_grad():
        Rt, Ut, _ = roll(pol, ST.copy()); acc = (pol(X) == Y).mean()
    mac = sum(a * b for a, b in zip((5,) + h, h + (2,)))
    print(f"{'dogrusal' if not h else 'MLP ' + 'x'.join(map(str, h))}: MAC {mac}, secim R {best[0]:.1f} (tur {best[2]}), "
          f"test R {Rt.mean():.1f} norm {norm(Rt):.3f}, dik orani {Ut.mean():.2f}, uzmana uyum {acc:.3f} "
          f"({(time.time() - t0) / 60:.1f} dk)", flush=True)
