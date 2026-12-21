"""Pendubot SALINIP-TEPEDE-TUTMA (cift sarkac, yalnizca omuz motoru). RealAIGym double_pendulum paketiyle ayni model:
  q'' = M(q)^-1 (D u - C(q, q') q' + G(q) - F(q')),  D = [[1, 0], [0, 0]]  (yalnizca 1. eklem tahrikli)
  M11 = I1 + I2 + l1^2 m2 + 2 l1 m2 r2 c2 + gr^2 Ir + Ir,  M12 = I2 + l1 m2 r2 c2 - gr Ir,  M22 = I2 + gr^2 Ir
  C = [[-2 q2' l1 m2 r2 s2, -q2' l1 m2 r2 s2], [q1' l1 m2 r2 s2, 0]]
  G = [-g m1 r1 s1 - g m2 (l1 s1 + r2 s12), -g m2 r2 s12],  F = [b1 q1' + cf1 atan(100 q1'), b2 q2' + cf2 atan(100 q2')]
  q = 0 asagi sarkik durum, q2 1. baglantiya gore (s12 = sin(q1 + q2)). Kaynak: double_pendulum belgeleri, dynamics.html.
Parametreler data/pendubot_param.json'dan okunur (train/pendubot_param.py, paketin tanimlanmis parametre dosyasindan
yazar). Dosya yoksa GECICI deger kullanilir (yalnizca bulut deneme kosusu icin; sonuclar raporlanmaz).
  baslangic: q1, q2, q1', q2' ~ U(-0.05, 0.05)       (asagida sarkik)
  gozlem (6): cos q1, sin q1, cos q2, sin q2, q1', q2'  (float32)
  eylem (9): omuz torku = TMAX * (a - 4) / 4, a = 0..8  (esit aralikli; 1. yarismanin DQN'i 9 kademe kullandi ama
        logaritmik aralikli, farkli robotta (design_A.0) ve tepede LQR'a devrederek)
  adim: RK4, dt = 0.01 s, kontrol 100 Hz (EvolSAC ile ayni; HistorySAC 50 Hz); bolum 1000 adim = 10 s (yarisma deneme
        suresi), erken bitis yok. Yarisma simulatoru RK4 dt 0.002 ile entegre eder; train/pendubot_yarisma.py ayni
        politikalari 5 x 0.002 alt adimla ve x0 = 0 baslangicla da oynatir (fark olmadigini gostermek icin).
  odul: u1 * u2 / (1 + 0.05 (q1'^2 + q2'^2)), u1 = (1 - cos q1) / 2 (1. baglanti dik = 1), u2 = (1 - cos(q1 + q2)) / 2
        (2. baglanti mutlak dik = 1); hiz carpani tepeden donerek gecmeyi cezalandirir (yalniz u1 u2 ile usta donuyordu)
  basari (rapor icin): son 2 s boyunca uc nokta yuksekligi >= 0.9 (l1 + l2)  [yarisma olcutunden siki: tepede KALMALI]
  yarisma basari olcutu (karsilastirma icin, basari_yarisma): uc nokta bir andan bolum sonuna kadar kesintisiz
        0.9 (l1 + l2) ustunde (paket analysis/leaderboard.py get_swingup_time, has_to_stay=True); bizimki daha siki
Kayitli adlar: Pendubot-v0 (10 Nm = parametre dosyasinin tl1'i, motor siniri; on tahminli deneme kosusu) ve
PendubotT6-v0 (6 Nm = yarisma simulasyonunun tork siniri: leaderboard/pendubot/simulation_v1-v3/sim_parameters.py
set_torque_limit([6.0, 0.0]); yarismayla karsilastirilabilir ayar budur).
Paketle karsilastirma (double_pendulum 1e8544e): parametreler design_C.1/model_1.1 (yarisma simulasyonu model_1.0'i
alip Ir, b, cf'yi sifirlar: ayni degerler); rhs, paketin model/plant.py forward_dynamics'iyle en cok 1e-13 goreli fark."""
import json, math, os
import numpy as np
import gymnasium as gym
from gymnasium import spaces

GECICI = {"m1": 0.6, "m2": 0.6, "l1": 0.2, "l2": 0.3, "r1": 0.2, "r2": 0.3, "I1": 0.6 * 0.2 ** 2, "I2": 0.6 * 0.3 ** 2,
          "b1": 0.0, "b2": 0.0, "cf1": 0.0, "cf2": 0.0, "g": 9.81, "Ir": 0.0, "gr": 6.0, "tmax": 2.0,
          "kaynak": "GECICI (bulut denemesi, raporlanmaz)"}
YOL = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data", "pendubot_param.json")
DT, T_MAX, N_ACT = 0.01, 1000, 9


def param():
    if os.path.exists(YOL):
        with open(YOL) as f:
            return json.load(f)
    return dict(GECICI)


P = param()
if os.environ.get("PB_TMAX"):  # yalnizca bulut denemesi icin
    P["tmax"] = float(os.environ["PB_TMAX"])


def rhs(s, u, p=P):
    q1, q2, d1, d2 = s
    s1, s2, c2, s12 = math.sin(q1), math.sin(q2), math.cos(q2), math.sin(q1 + q2)
    m2, l1, r2 = p["m2"], p["l1"], p["r2"]
    k = l1 * m2 * r2
    M11 = p["I1"] + p["I2"] + l1 * l1 * m2 + 2 * k * c2 + p["gr"] ** 2 * p["Ir"] + p["Ir"]
    M12 = p["I2"] + k * c2 - p["gr"] * p["Ir"]
    M22 = p["I2"] + p["gr"] ** 2 * p["Ir"]
    Cq1 = -2 * d2 * k * s2 * d1 - d2 * k * s2 * d2
    Cq2 = d1 * k * s2 * d1
    G1 = -p["g"] * p["m1"] * p["r1"] * s1 - p["g"] * m2 * (l1 * s1 + r2 * s12)
    G2 = -p["g"] * m2 * r2 * s12
    F1 = p["b1"] * d1 + p["cf1"] * math.atan(100 * d1)
    F2 = p["b2"] * d2 + p["cf2"] * math.atan(100 * d2)
    b1, b2 = u - Cq1 + G1 - F1, -Cq2 + G2 - F2
    det = M11 * M22 - M12 * M12
    return (d1, d2, (M22 * b1 - M12 * b2) / det, (M11 * b2 - M12 * b1) / det)


def step_state(s, u, p=P, dt=DT):
    k1 = rhs(s, u, p)
    k2 = rhs(tuple(x + 0.5 * dt * k for x, k in zip(s, k1)), u, p)
    k3 = rhs(tuple(x + 0.5 * dt * k for x, k in zip(s, k2)), u, p)
    k4 = rhs(tuple(x + dt * k for x, k in zip(s, k3)), u, p)
    return tuple(x + dt / 6 * (a + 2 * b + 2 * c + d) for x, a, b, c, d in zip(s, k1, k2, k3, k4))


def torque(a, p=P):
    return p["tmax"] * (int(a) - 4) / 4.0


def obs_of(s):
    q1, q2, d1, d2 = s
    return np.array([math.cos(q1), math.sin(q1), math.cos(q2), math.sin(q2), d1, d2], dtype=np.float32)


HIZ_CEZA = float(os.environ.get("PB_HC", "0.05"))  # deneme icin ortamdan degistirilebilir; raporlanan kosu varsayilani


def odul(s):
    """u1 * u2 / (1 + c (q1'^2 + q2'^2)): tepede durmak 1, tepeden hizla gecmek (donme) neredeyse 0."""
    q1, q2, d1, d2 = s
    return (1 - math.cos(q1)) / 2 * (1 - math.cos(q1 + q2)) / 2 / (1 + HIZ_CEZA * (d1 * d1 + d2 * d2))


def yukseklik(s, p=P):
    """Uc noktanin taban eklemine gore yuksekligi (m); dik = l1 + l2, asagi = -(l1 + l2)."""
    return -p["l1"] * math.cos(s[0]) - p["l2"] * math.cos(s[0] + s[1])


class Pendubot(gym.Env):
    metadata = {"render_modes": []}

    def __init__(self, render_mode=None, tmax=None):
        self.tmax = P["tmax"] if tmax is None else float(tmax)
        hi = np.array([1, 1, 1, 1, np.finfo(np.float32).max, np.finfo(np.float32).max], dtype=np.float32)
        self.observation_space = spaces.Box(-hi, hi, dtype=np.float32)
        self.action_space = spaces.Discrete(N_ACT)
        self.state, self.t = None, 0

    def reset(self, seed=None, options=None):
        super().reset(seed=seed)
        self.state = tuple(float(v) for v in self.np_random.uniform(-0.05, 0.05, size=4))
        self.t = 0
        return obs_of(self.state), {}

    def step(self, a):
        self.state = step_state(self.state, self.tmax * (int(a) - 4) / 4.0)
        self.t += 1
        return obs_of(self.state), odul(self.state), False, self.t >= T_MAX, {}


def register():
    if "Pendubot-v0" not in gym.registry:
        gym.register("Pendubot-v0", entry_point=Pendubot, max_episode_steps=None)
    if "PendubotT6-v0" not in gym.registry:   # yarisma simulasyonunun tork siniri (6 Nm)
        gym.register("PendubotT6-v0", entry_point=Pendubot, max_episode_steps=None, kwargs={"tmax": 6.0})


register()


def basari(policy, seed, p=P, tmax=None):
    """Bir bolum oynatir: (toplam odul, basarili mi). policy: gozlem -> eylem."""
    env = Pendubot(tmax=tmax)
    obs, _ = env.reset(seed=seed)
    R, h = 0.0, []
    for _ in range(T_MAX):
        obs, r, _, _, _ = env.step(policy(obs))
        R += r
        h.append(yukseklik(env.state, p))
    son = np.array(h[-200:])
    return R, bool((son >= 0.9 * (p["l1"] + p["l2"])).all())


def basari_yarisma(h, p=P):
    """Yarisma olcutu (paket get_swingup_time, method height, has_to_stay; dongusuyle birebir): sondan ikinci ornek
    0.9 (l1 + l2) ustundeyse basarili (paket son ornege bakmiyor); tepeye varis indeksi = bitise kadar suren son
    kesintisiz 'yukarida' diliminin basi."""
    up = np.asarray(h) > 0.9 * (p["l1"] + p["l2"])
    i = len(up) - 1
    for j in range(len(up) - 2, 0, -1):
        if up[j]:
            i = j
        else:
            break
    return i < len(up) - 1, i
