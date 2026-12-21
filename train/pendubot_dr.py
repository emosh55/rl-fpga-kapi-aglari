"""Pendubot 6 Nm, RASTGELE BOZULMALI egitim ortami (alan rastgelelestirme): PendubotT6R-v0.
Amac: yarisma dayaniklilik testinde (train/pendubot_saglam.py) zayif cikan olcutlere (hiz olcum gurultusu, gecikme,
2. kol model hatasi) karsi gurbuz usta ve ogrenci egitmek. Bozulmalar dayaniklilik testinin ayni aralik ve kurallariyla
(double_pendulum 1e8544e, robustness_v2) ama her bolumde rastgele cekilir; test izgaralari ve tohumlari egitimde
kullanilmaz (test x0 = 0 ve sabit izgara, burada x0 ~ U(-0.05, 0.05) ve rastgele deger).
Her bolumde 6 grubun her biri P_GRUP olasilikla etkin:
  model     her parametre P_PAR olasilikla: m1r1, I1, m2r2, m2, I2 carpan U(0.75, 1.25); b1, b2 U(-0.1, 0.1);
            cf1, cf2 U(-0.2, 0.2); Ir U(0, 1e-4)
  olcum     hizlara N(0, s^2), s ~ U(0, 0.5)
  tork      N(0, s^2), s ~ U(0, 1.1) (benzetim adimi basina)
  tepki     u' = u_son + r (u - u_son), r ~ U(0.1, 2.0)
  gecikme   konum + hiz, d ~ U(0, 0.04) s  (n = int(d / 0.002) + 1 benzetim adimi geriden)
  darbe     1. eklemde 3 Gauss tork darbesi (genlik 0.5..5 Nm, sigma 0.05..0.1 s), testteki uretecle
Fizik testteki gibi: kontrol 100 Hz, her eylem 5 x RK4 dt 0.002 alt adim, tork siniri 6 Nm, darbe kirpmadan sonra.
Gozlem: olculen durumdan (gecikmeli, gurultulu) train/pendubot.py ile ayni 6 boyut. Odul ve bitis gercek durumdan,
train/pendubot.py ile ayni (u1 u2 / (1 + 0.05 v^2), 1000 adim).
PendubotT6R5-v0 (500 Hz): ayni ortam, eylem basina 1 alt adim, 5000 karar, odul x 1/5 (docs/pendubot_500_tahmin.md)."""
import math
from collections import deque
import numpy as np
import gymnasium as gym
import pendubot as pb

P_GRUP, P_PAR = 0.4, 0.3
ALT, DT_ALT = 5, 0.002
MAX_GEC = int(0.04 / DT_ALT) + 1
V_MAX = 100.0   # rad/s; bunu asan ya da sonlu olmayan durumda bolum biter (GPU makinesinde 8.1M adimda bir bolum NaN uretti)


def darbe_dizisi(rs, tmax=10.0, dt=DT_ALT, n_per_joint=3, min_t_dist=1.0, sigma_minmax=(0.05, 0.1),
                 amplitude_min_max=(0.5, 5.0)):
    """double_pendulum simulation/perturbations.py get_random_gauss_perturbation_array (yalnizca 1. eklem dondurulur;
    pendubotta 2. eklemin darbesi B = [[1, 0], [0, 0]] yuzunden etkisiz)."""
    n = 2 * n_per_joint
    wiggle_room = (tmax - (n + 1) * min_t_dist) / n
    mu = []
    for i in range(n):
        mu.append((min_t_dist if i == 0 else mu[-1] + min_t_dist) + rs.rand() * wiggle_room)
    rs.shuffle(mu)
    mu = np.reshape(mu, (2, n_per_joint))
    sigma = sigma_minmax[0] + rs.rand(2, n_per_joint) * (sigma_minmax[1] - sigma_minmax[0])
    amp_range = amplitude_min_max[1] - amplitude_min_max[0]
    amp = rs.uniform(-amp_range, amp_range, size=(2, n_per_joint))
    amp += amplitude_min_max[0] * np.sign(amp)
    t = np.arange(0, tmax, dt)
    return np.sum([amp[0][i] * np.exp(-np.power(t - mu[0][i], 2.0) / (2 * sigma[0][i] ** 2.0))
                   for i in range(n_per_joint)], axis=0)


class PendubotDR(pb.Pendubot):
    ALT_N = ALT     # karar basina benzetim alt adimi: 5 = 100 Hz (PendubotT6R-v0), 1 = 500 Hz (PendubotT6R5-v0)

    def __init__(self, render_mode=None, tmax=6.0):
        super().__init__(tmax=tmax)

    def reset(self, seed=None, options=None):
        super().reset(seed=seed)
        g = self.np_random
        p = dict(pb.P)
        on = lambda q=P_GRUP: g.random() < q
        if on():
            for k in ("r1", "I1", "r2", "m2", "I2"):      # m1r1 / m2r2: kutle sabit, r carpanla (testteki gibi)
                if on(P_PAR):
                    p[k] = p[k] * g.uniform(0.75, 1.25)
            for k, lo, hi in (("b1", -.1, .1), ("b2", -.1, .1), ("cf1", -.2, .2), ("cf2", -.2, .2), ("Ir", 0, 1e-4)):
                if on(P_PAR):
                    p[k] = g.uniform(lo, hi)
        self.p = p
        self.sig_olc = g.uniform(0, 0.5) if on() else 0.0
        self.sig_u = g.uniform(0, 1.1) if on() else 0.0
        self.r = g.uniform(0.1, 2.0) if on() else 1.0
        self.n_gec = int(g.uniform(0, 0.04) / DT_ALT) + 1 if on() else 1
        self.darbe = darbe_dizisi(np.random.RandomState(int(g.integers(2 ** 31)))) if on() else None
        self.gecmis = deque([self.state], maxlen=MAX_GEC + 1)
        self.u_son, self.k = 0.0, 0
        return self._olc(), {}

    def _olc(self):
        s = self.gecmis[-min(self.n_gec, len(self.gecmis))]   # paket: x_values[max(-n, -len)]
        q1, q2, d1, d2 = s
        if self.sig_olc:
            d1 += self.sig_olc * self.np_random.standard_normal()
            d2 += self.sig_olc * self.np_random.standard_normal()
        return pb.obs_of((q1, q2, d1, d2))

    def step(self, a):
        u = self.tmax * (int(a) - 4) / 4.0
        son = self.state
        for _ in range(self.ALT_N):
            nu = self.u_son + self.r * (u - self.u_son)
            if self.sig_u:
                nu += self.sig_u * self.np_random.standard_normal()
            nu = min(max(nu, -self.tmax), self.tmax)
            if self.darbe is not None and self.k < len(self.darbe):
                nu += self.darbe[self.k]
            self.state = pb.step_state(self.state, nu, self.p, DT_ALT)
            if not all(math.isfinite(v) for v in self.state) or max(abs(self.state[2]), abs(self.state[3])) > V_MAX:
                # sayisal patlama ya da kontrolden cikmis donme: bolum biter, odul 0, gozlem son sonlu durumdan
                if not all(math.isfinite(v) for v in son):
                    son = (0.0, 0.0, 0.0, 0.0)
                q1, q2, d1, d2 = son
                self.state = son
                self.t += 1
                return pb.obs_of((q1, q2, min(max(d1, -V_MAX), V_MAX), min(max(d2, -V_MAX), V_MAX))), 0.0, True, False, \
                    {"kacak": True}
            son = self.state
            self.gecmis.append(self.state)
            self.u_son = nu
            self.k += 1
        self.t += 1
        if self.ALT_N == ALT:
            return self._olc(), pb.odul(self.state), False, self.t >= pb.T_MAX, {}
        # 500 Hz: bolum yine 10 s (5000 karar); odul adim suresiyle olceklenir (x 1/5), bolum odulu 100 Hz ile ayni olcekte
        return self._olc(), pb.odul(self.state) * self.ALT_N / ALT, False, self.t >= pb.T_MAX * ALT // self.ALT_N, {}


class PendubotDR500(PendubotDR):
    """Ayni bozulmali ortam, kontrol 500 Hz: her eylem tek RK4 alt adimi (2 ms). Bozulmalar saniye cinsinden ayni
    (gecikme 0-40 ms, darbe zamanlari, tork tepkisi alt adim basina), yani yalnizca karar hizi degisir."""
    ALT_N = 1


if "PendubotT6R-v0" not in gym.registry:
    gym.register("PendubotT6R-v0", entry_point=PendubotDR, max_episode_steps=None)
if "PendubotT6R5-v0" not in gym.registry:
    gym.register("PendubotT6R5-v0", entry_point=PendubotDR500, max_episode_steps=None)
