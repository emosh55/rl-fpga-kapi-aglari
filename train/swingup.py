"""Araba-sarkac SWING-UP: CartPole-v1 ile ayni fizik (gymnasium 1.x Euler adimi, sabitler ve islem sirasi
sw/hil_fizik.h ve gen/gen_hil.step_c ile ayni), ama sarkac ASAGIDA baslar ve aci siniri yoktur.
  baslangic: x, x_dot, theta_dot ~ U(-0.05, 0.05); theta = pi + U(-0.05, 0.05)
  gozlem (5): x, x_dot, cos(theta), sin(theta), theta_dot   (float32; dogrusal politikaya en elverisli ozellikler)
  eylem (2): 0 = -10 N, 1 = +10 N (CartPole ile ayni)
  odul: (1 + cos(theta)) / 2 her adimda (dik = 1, asagi = 0); |x| > 2.4 olursa bolum biter (terminated)
  sure: 500 adim (10 s, truncated)
Kayitli ad: CartPoleSwingUp-v0 (import train.swingup ya da swingup.register()). Vektor hali: step_batch (numpy)."""
import math
import numpy as np
import gymnasium as gym
from gymnasium import spaces

G, MC, MP, LEN, FMAG, TAU = 9.8, 1.0, 0.1, 0.5, 10.0, 0.02
TM, PML = MP + MC, MP * LEN
X_LIM, T_MAX = 2.4, 500


def step_state(s, a, cos=math.cos, sin=math.sin):
    """Tek durum (tuple), CartPole Euler adimi; hil_fizik.h ile ayni islem sirasi. Dondurur: yeni durum, x tasti mi."""
    x, xd, th, thd = s
    f = FMAG if a == 1 else -FMAG
    c, sn = cos(th), sin(th)
    temp = (f + PML * (thd * thd) * sn) / TM
    thacc = (G * sn - c * temp) / (LEN * (4.0 / 3.0 - MP * (c * c) / TM))
    xacc = temp - PML * thacc * c / TM
    x, xd, th, thd = x + TAU * xd, xd + TAU * xacc, th + TAU * thd, thd + TAU * thacc
    return (x, xd, th, thd), bool(x < -X_LIM or x > X_LIM)


def obs_of(s):
    x, xd, th, thd = s
    return np.array([x, xd, math.cos(th), math.sin(th), thd], dtype=np.float32)


class CartPoleSwingUp(gym.Env):
    metadata = {"render_modes": []}

    def __init__(self, render_mode=None):
        hi = np.array([X_LIM * 2, np.finfo(np.float32).max, 1.0, 1.0, np.finfo(np.float32).max], dtype=np.float32)
        self.observation_space = spaces.Box(-hi, hi, dtype=np.float32)
        self.action_space = spaces.Discrete(2)
        self.state, self.t = None, 0

    def reset(self, seed=None, options=None):
        super().reset(seed=seed)
        u = self.np_random.uniform(-0.05, 0.05, size=4)
        self.state = (float(u[0]), float(u[1]), math.pi + float(u[2]), float(u[3]))
        self.t = 0
        return obs_of(self.state), {}

    def step(self, a):
        self.state, term = step_state(self.state, int(a))
        self.t += 1
        r = 0.0 if term else (1.0 + math.cos(self.state[2])) / 2.0
        return obs_of(self.state), r, term, self.t >= T_MAX, {}


def register():
    if "CartPoleSwingUp-v0" not in gym.registry:
        gym.register("CartPoleSwingUp-v0", entry_point=CartPoleSwingUp, max_episode_steps=None)


register()


# ---- vektor hali (ARS ve hizli degerlendirme icin; ayni formul, numpy dizileri) ----
def reset_batch(rng, n):
    u = rng.uniform(-0.05, 0.05, size=(n, 4))
    u[:, 2] += math.pi
    return u


def obs_batch(S):
    return np.stack([S[:, 0], S[:, 1], np.cos(S[:, 2]), np.sin(S[:, 2]), S[:, 3]], 1).astype(np.float32)


def step_batch(S, A):
    x, xd, th, thd = S.T
    f = np.where(A == 1, FMAG, -FMAG)
    c, sn = np.cos(th), np.sin(th)
    temp = (f + PML * (thd * thd) * sn) / TM
    thacc = (G * sn - c * temp) / (LEN * (4.0 / 3.0 - MP * (c * c) / TM))
    xacc = temp - PML * thacc * c / TM
    S = np.stack([x + TAU * xd, xd + TAU * xacc, th + TAU * thd, thd + TAU * thacc], 1)
    return S, (S[:, 0] < -X_LIM) | (S[:, 0] > X_LIM)


def rollout_batch(policy, S):
    """policy: (N,5) gozlem -> (N,) eylem. Dondurur: bolum basina toplam odul (N,)."""
    n = len(S)
    R = np.zeros(n)
    alive = np.ones(n, bool)
    for _ in range(T_MAX):
        A = policy(obs_batch(S))
        S, term = step_batch(S, A)
        alive &= ~term
        R += np.where(alive, (1.0 + np.cos(S[:, 2])) / 2.0, 0.0)
        if not alive.any():
            break
    return R
