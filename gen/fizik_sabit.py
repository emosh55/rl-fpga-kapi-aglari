"""Yonga ustu dongu icin CartPole fiziginin sabit noktali modeli. Bu dosya donanimin TANIMIDIR: VHDL
(gen/gen_dongu.py) ve ARM C esi bu islemleri bit bit ayni yapar ve bununla karsilastirilir.

Sayilar: isaretli 32 bit, F = 24 kesir biti (Q8.24, aralik +-128, adim 6e-8). Sabitler kendi kesir bitleriyle
(FC[ad]) 32 bite sigdirilir. Carpim: (a * b + 2^(f-1)) >> f (aritmetik kaydirma, yariyi yukari yuvarlar), 64 bit ara sonuc.
Gymnasium CartPole-v1 (euler) adimi:
  temp   = (f + pml * thd^2 * sin) / tm
  thacc  = (g * sin - cos * temp) / (l * (4/3 - mp * cos^2 / tm))
  xacc   = temp - pml * thacc * cos / tm
  x += tau * xd; xd += tau * xacc; th += tau * thd; thd += tau * thacc
Yaklasimlar (hepsi |th| <= 12 derece = 0.2095 rad icin; adim yalnizca dusmemis durumdan hesaplanir):
  sin = th (1 + th^2 (-1/6 + th^2 / 120))                  kesme hatasi <= th^7/5040 = 3.6e-9 (< 1 LSB = 6e-8)
  cos = 1 + th^2 (-1/2 + th^2 (1/24 - th^2 / 720))         kesme hatasi <= th^8/40320 = 9.4e-11
  1 - cos^2 = sin^2 oldugundan payda = l*(4/3 - mp/tm) + l*mp/tm * sin^2 = P0 (1 + k s2), s2 = sin^2
  1 / payda = (1/P0) (1 - u)(1 + u^2), u = k s2 <= 0.0032   (= 1 - u + u^2 - u^3, kesme hatasi u^4 = 1e-10)
Bolme yok, trigonometri yok: yalnizca carpma ve toplama. Dusme sinirlari tam: x > 2.4 <=> X > floor(2.4 * 2^F).
Termometre de tam: gercek deger > t <=> X > floor(t * 2^F) (X tamsayi). Kullanim: python gen/fizik_sabit.py"""
import math, os, sys
import numpy as np

F = 24
ONE = 1 << F
G, MC, MP, L, FMAG, TAU = 9.8, 1.0, 0.1, 0.5, 10.0, 0.02
TM, PML = MP + MC, MP * L
P0 = L * (4.0 / 3.0 - MP / TM)
K = L * MP / TM / P0
CONST = {  # ad: deger
    "S5": 1.0 / 120, "S3": -1.0 / 6,
    "C6": -1.0 / 720, "C4": 1.0 / 24, "C2": -0.5,
    "PML_TM": PML / TM, "G": G, "K": K, "R0": 1.0 / P0, "TAU": TAU, "TPM": TAU * PML / TM,
}


def frac_bits(v):
    """|v| * 2^fc < 2^30 olacak en buyuk fc (en cok 31)."""
    fc = 31
    while abs(v) * 2.0 ** fc >= 2.0 ** 30:
        fc -= 1
    return fc


FC = {k: frac_bits(v) for k, v in CONST.items()}
CQ = {k: int(round(v * 2.0 ** FC[k])) for k, v in CONST.items()}
F_TM = int(round(FMAG / TM * ONE))          # kuvvet / tm, Q24 (eklenen terim)
X_LIM = math.floor(2.4 * ONE)              # x > 2.4  <=> X > X_LIM;  x < -2.4 <=> X < -X_LIM (2.4*2^24 tamsayi degil)
TH_LIM = math.floor(12 * 2 * math.pi / 360 * ONE)
assert 2.4 * ONE != X_LIM and 12 * 2 * math.pi / 360 * ONE != TH_LIM
I32 = (-(1 << 31), (1 << 31) - 1)


def chk(v):
    assert I32[0] <= v <= I32[1], f"32 bit tasma: {v}"
    return v


def mul(a, b, f=F):
    """(a*b + 2^(f-1)) >> f, Python >> negatifte aritmetik (taban). 32 bit sonuc."""
    return chk((a * b + (1 << (f - 1))) >> f)


def mulc(a, name):
    return mul(a, CQ[name], FC[name])


def c_q24(name):
    """Toplanan sabitler Q24'te."""
    return int(round(CONST[name] * ONE)) if name in CONST else {"ONE": ONE}[name]


# Adim, islem listesi olarak. Her satir: (hedef, a, b, ek, eksi):
#   hedef = ek - yuv(a*b)  (eksi True) ya da  ek + yuv(a*b);  yuv(p) = (p + 2^(f-1)) >> f
#   b "#AD" ise sabit (f = FC[AD]), yoksa yazmac (f = F). ek: yazmac adi, "$AD" Q24 sabiti, "$F_A" = +-F_TM
#   (eyleme gore) ya da None. b None ise carpma yok: hedef = ek - a (yalnizca eksi True kullanilir).
# VHDL (gen/gen_dongu.py) ayni listeden uretilir; zamanlama oradaki cizelgeleyicide.
OPS = [
    ("th2", "th", "th", None, False),
    ("thd2", "thd", "thd", None, False),
    ("nx", "xd", "#TAU", "x", False),
    ("nth", "thd", "#TAU", "th", False),
    ("th3", "th", "th2", None, False),
    ("sp", "th2", "#S5", "$S3", False),
    ("cp1", "th2", "#C6", "$C4", False),
    ("sn", "th3", "sp", "th", False),          # sin = th + th^3 (-1/6 + th^2/120)
    ("cp2", "th2", "cp1", "$C2", False),
    ("cs", "th2", "cp2", "$ONE", False),       # cos = 1 + th^2 (-1/2 + th^2 (1/24 - th^2/720))
    ("s2", "sn", "sn", None, False),
    ("gs", "sn", "#G", None, False),
    ("t1", "thd2", "sn", None, False),
    ("temp", "t1", "#PML_TM", "$F_A", False),  # (f + pml thd^2 sin) / tm
    ("ks", "s2", "#K", None, False),
    ("num", "cs", "temp", "gs", True),         # g sin - cos temp
    ("ks2", "ks", "ks", None, False),
    ("omk", "ks", None, "$ONE", True),         # 1 - k s2 (carpmasiz)
    ("r", "omk", "ks2", "omk", False),         # (1-u)(1+u^2) = 1 - u + u^2 - u^3 = 1/(1+u) + O(u^4)
    ("nR", "num", "#R0", None, False),
    ("thacc", "nR", "r", None, False),         # num / (l (4/3 - mp cos^2 / tm))
    ("nthd", "thacc", "#TAU", "thd", False),
    # xd + tau xacc = (xd + tau temp) - thacc (cos tau pml / tm): iki carpma duzeyi kisalir
    ("xdt", "temp", "#TAU", "xd", False),
    ("csk", "cs", "#TPM", None, False),
    ("nxd", "thacc", "csk", "xdt", True),
]
STATE = ("x", "xd", "th", "thd")
NEXT = ("nx", "nxd", "nth", "nthd")


def run_ops(s, a):
    R = dict(zip(STATE, s))
    for dst, x, y, ek, neg in OPS:
        if y is None:
            p = R[x]
        elif y.startswith("#"):
            p = mulc(R[x], y[1:])
        else:
            p = mul(R[x], R[y])
        if ek is None:
            e = 0
        elif ek == "$F_A":
            e = F_TM if a == 1 else -F_TM
        elif ek.startswith("$"):
            e = c_q24(ek[1:])
        else:
            e = R[ek]
        R[dst] = chk(e - p if neg else e + p)
    return R


def step(s, a):
    """s = (X, XD, TH, THD) Q24 tamsayi -> (yeni durum, dustu mu). VHDL bunu bit bit yapar."""
    R = run_ops(s, a)
    nx, nxd, nth, nthd = (R[k] for k in NEXT)
    return (nx, nxd, nth, nthd), (nx > X_LIM or nx < -X_LIM or nth > TH_LIM or nth < -TH_LIM)


def to_q(v):
    return int(round(float(v) * ONE))


def from_q(s):
    return tuple(v / ONE for v in s)


def thr_q(net):
    """Esikler Q24 tamsayi: bit = X > floor(t * 2^F)."""
    T = np.asarray(net["encoding"]["thresholds"], dtype=np.float32)
    return [[math.floor(float(t) * ONE) for t in row] for row in T]


def policy_q(net):
    """Sabit noktali durum -> eylem, ref.forward_bits ile (termometre tamsayi esiklerle)."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import ref
    TQ = thr_q(net)
    D, Kt = len(TQ), len(TQ[0])

    def act(s):
        bits = np.array([[int(s[d] > TQ[d][j]) for d in range(D) for j in range(Kt)]], dtype=np.uint8)
        return int(ref.action_from_scores(ref.scores_from_out(net, ref.forward_bits(net, bits)))[0])
    return act


def episode(s0, act, max_steps=500):
    s, n, acts = s0, 0, []
    while n < max_steps:
        a = act(s)
        acts.append(a)
        s, term = step(s, a)
        n += 1
        if term:
            break
    return n, s, acts


def main():
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import ref, gen_hil
    import gymnasium as gym
    print(f"F={F}; sabitler (deger, kesir biti, tamsayi):")
    for k in CONST:
        print(f"  {k:7s} {CONST[k]: .10f}  fc={FC[k]:2d}  {CQ[k]}")
    print(f"  F_TM={F_TM} X_LIM={X_LIM} TH_LIM={TH_LIM}")

    # 1. Tek adim dogrulugu: gymnasium'un gercek yorungelerindeki durumlarda sabit noktali adim vs float64 adim.
    rng = np.random.default_rng(0)
    err = np.zeros(4)
    n = 0
    for seed in range(20000, 20020):
        env = gym.make("CartPole-v1")
        env.reset(seed=seed)
        done = False
        while not done:
            st = tuple(float(v) for v in env.unwrapped.state)
            a = int(rng.integers(2)) if rng.random() < 0.5 else int(st[2] + 0.5 * st[3] > 0)
            want, _ = gen_hil.step_c(st, a)
            got, _ = step(tuple(to_q(v) for v in st), a)
            err = np.maximum(err, np.abs(np.array(from_q(got)) - np.array(want)))
            _, _, term, trunc, _ = env.step(a)
            done = term or trunc
            n += 1
    print(f"\n1. Tek adim, {n} durum: en buyuk mutlak hata x {err[0]:.2e}, xd {err[1]:.2e}, th {err[2]:.2e}, "
          f"thd {err[3]:.2e} (1 LSB = {1 / ONE:.1e})")

    # 2. Kapali dongu: test tohumlari 20000-20099, sabit noktali fizik + tamsayi termometre + kapi agi.
    print("\n2. Kapali dongu (100 test bolumu), odul: sabit noktali fizik / float64 fizik (gen_hil, beklenen)")
    for path in ["data/nets/cartpole_G-2x32_k16_tau3_s0.json", "data/nets/cartpole_G-2x128_k16_tau8_s0.json"]:
        net = ref.load_net(path)
        act = policy_q(net)
        R_q, R_f, same, ilk = [], [], 0, []
        for seed in gen_hil.TEST_SEEDS:
            env = gym.make("CartPole-v1")
            obs, _ = env.reset(seed=seed)
            s0 = tuple(float(v) for v in env.unwrapped.state)
            nq, _, aq = episode(tuple(to_q(v) for v in s0), act)
            R_q.append(nq)
            # float64 fizik, ayni ag (gymnasium yolu): gen_hil.play ile ayni
            s, nf, af, done = s0, 0, [], False
            while not done:
                a = int(ref.act(net, np.asarray(s, dtype=np.float32)[None])[0])
                af.append(a)
                s, term = gen_hil.step_c(s, a)
                nf += 1
                done = term or nf >= 500
            R_f.append(nf)
            k = next((i for i, (p, q) in enumerate(zip(aq, af)) if p != q), None)
            same += k is None and len(aq) == len(af)
            ilk.append(k if k is not None else min(len(aq), len(af)))
        print(f"  {os.path.basename(path):40s} ort {np.mean(R_q):.2f} / {np.mean(R_f):.2f}, "
              f"eylem dizisi birebir ayni {same}/100, ilk eylem farki adim medyan {int(np.median(ilk))} "
              f"(en erken {min(ilk)})")


if __name__ == "__main__":
    main()
