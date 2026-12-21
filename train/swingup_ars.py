"""Swing-up on denemesi 2: dogrusal politika dogrudan ARS ile (Mania 2018 V2-t; 32 yon, en iyi 16, lr 0.02, nu 0.03).
Kullanim: python train/swingup_ars.py TOHUM YINELEME; secim tohumlari 10000-10099 uzerinde R yazar."""
import os, sys, time, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import swingup as sw
# ARS (Mania 2018, V2-t): dogrusal politika a = [w.o_n + b > 0], o_n = (o - mu)/sd (durum istatistikleri ARS gibi yuruyen)
rng = np.random.default_rng(int(sys.argv[1]) if len(sys.argv) > 1 else 0)
D = 5; th = np.zeros(D + 1); mu = np.zeros(D); sd = np.ones(D)
lr, nu, ndir, top, it_max = 0.02, 0.03, 32, 16, int(sys.argv[2]) if len(sys.argv) > 2 else 400
def pol(t):
    return lambda O: ((O - mu) / sd @ t[:D] + t[D] > 0).astype(int)
best, t0 = -1, time.time()
for it in range(it_max):
    S0 = sw.reset_batch(rng, 8)
    dl = rng.standard_normal((ndir, D + 1))
    rp = np.array([sw.rollout_batch(pol(th + nu * d), S0.copy()).mean() for d in dl])
    rm = np.array([sw.rollout_batch(pol(th - nu * d), S0.copy()).mean() for d in dl])
    k = np.argsort(-np.maximum(rp, rm))[:top]
    sr = np.concatenate([rp[k], rm[k]]).std() + 1e-8
    th = th + lr / (top * sr) * ((rp[k] - rm[k])[:, None] * dl[k]).sum(0)
    # gozlem istatistikleri: bir yuvarlamadan
    S = sw.reset_batch(rng, 16); Os = []
    for _ in range(200):
        O = sw.obs_batch(S); Os.append(O); S, _ = sw.step_batch(S, pol(th)(O))
    Os = np.concatenate(Os); mu = 0.9 * mu + 0.1 * Os.mean(0); sd = np.maximum(0.9 * sd + 0.1 * Os.std(0), 1e-3)
    if it % 25 == 0 or it == it_max - 1:
        R = sw.rollout_batch(pol(th), sw.reset_batch(np.random.default_rng(10000), 100))
        best = max(best, R.mean())
        print(f"it {it} secim R {R.mean():.1f} (en iyi {best:.1f}) {(time.time()-t0)/60:.1f} dk", flush=True)
