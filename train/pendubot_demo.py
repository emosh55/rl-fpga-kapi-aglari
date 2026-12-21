"""Pendubot demo senaryolari: tepede dengede duran pendubota tek bir itme; iki gurbuz politika ayni itmeyi gorur.
  sol: gurbuz 8 bit 64 (pendubot_t6r_K-64_b8_m_s0), kartta NEON
  sag: gurbuz 8 bit 64x32 (pendubot_t6r_K-64x32_b8_m_s0), kartta FPGA cekirdegi
Benzetim yarismanin robustness_v2 benzetimi (train/pendubot_saglam.py benzet): x0 = 0, dt 0.002, 10 s, 100 Hz kontrol,
r = 1, gurultu ve gecikme yok; tek fark darbe dizisi: 1. eklemde tek Gauss itme A exp(-(t - t_p)^2 / (2 s^2)),
t = n dt (n = 0..4999), math.exp ile (kartta da exp; bilgisayardaki C ile bit bit ayni).
Iki ters matris:
  np  paketin np.linalg.inv'i (pendubot_saglam.ivme; bu makinenin OpenBLAS'i, bir terimde FMA kullaniyor)
  c   kart C'si ile ayni acik formul (sw/pb_demo_fizik.h; FMA yok); bilgisayardaki C bununla bit bit ayni olmali
Kararlilik: her senaryo m1 * (1 + j 1e-12), j = 0..7, iki ters matrisle = 16 olcum. Secim: 16 olcumun hepsinde
itmeden once ikisi de tepede (uc nokta >= 0.9 (l1 + l2)), sol duser (uc nokta eksenin altina iner), sag dusmez. 10. s'deki
yarisma basarisi itmesiz bolumde bile 8 olcumun 6'sinda (son hiz olcutu kaotik), bu yuzden secimde yok, yalnizca yazilir.
Ters durumlar (sag duser, sol dusmez) da sayilir.
Ikinci demo kumesi: yarismanin 210 "model" bolumu (Ir, m1r1, I1, b1, cf1, m2r2, m2, I2, b2, cf2 izgaralari; itme yok),
ayni 16 olcumle (j icin pendubot_gurultu gibi bolumler(P0 * (1 + j 1e-12)) yeniden kurulur).
  python train/pendubot_demo.py tara      -> results/pendubot_demo_tarama.csv, results/pendubot_demo_ozet.txt
  python train/pendubot_demo.py model     -> results/pendubot_demo_model.csv (bolum basina 16 olcumde basari sayisi)
  python train/pendubot_demo.py denetim   -> benzet_iz(np) = pendubot_saglam.benzet (50 darbe + 210 model, bit bit)"""
import argparse, csv, math, os, sys, time
from multiprocessing import Pool
import numpy as np

KOK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
sys.path.insert(0, os.path.join(KOK, "train"))
sys.path.insert(0, os.path.join(KOK, "gen"))
import pendubot_saglam as ps

ON = "pendubot_t6r"
SOL, SAG = "K-64_b8_m", "K-64x32_b8_m"
KAYIT = 10              # her 10 benzetim adiminda bir kare (50 Hz)
T_PL = (4.0, 5.0, 6.0)
SIG = (0.05, 0.1)
GENLIK = tuple(s * a for a in np.arange(0.5, 6.01, 0.5) for s in (1, -1))


def n_adim():
    n, t = 0, 0.0
    while t < ps.TF:
        t += ps.DT
        n += 1
    return n


def itme_dizisi(t_p, A, sig, n=None):
    """Tek Gauss itme; t = n dt; math.exp (glibc). Uzunluk = len(np.arange(0, TF, DT))."""
    n = n or len(np.arange(0, ps.TF, ps.DT))
    return np.array([A * math.exp(-((i * ps.DT - t_p) * (i * ps.DT - t_p)) / (2.0 * sig * sig)) for i in range(n)])


def ivme_c(x, tau0, p):
    """pendubot_saglam.ivme ile ayni terimler; ters matris acik formulle (kart C'si sw/pb_demo_fizik.h ile ayni sira):
    r0 = 1/m00, l = m01 r0, r1 = 1/(m11 - l m01); Mi10 = Mi01 = (-l) r1 (Mi01 = (0 - m01 r1) r0), Mi11 = r1,
    Mi00 = (1 - m01 Mi10) r0. Simetrik M'de Mi01 ve Mi10 ayri hesaplanir (paket gibi)."""
    q1, q2, v1, v2 = x[:, 0], x[:, 1], x[:, 2], x[:, 3]
    c2, s2 = np.cos(q2), np.sin(q2)
    m00 = p["I1"] + p["I2"] + p["m2"] * (p["l1"] * p["l1"]) + 2 * p["m2"] * p["l1"] * p["r2"] * c2 + (p["gr"] * p["gr"]) * p["Ir"] + p["Ir"]
    m01 = p["I2"] + p["m2"] * p["l1"] * p["r2"] * c2 - p["gr"] * p["Ir"]
    m11 = p["I2"] + (p["gr"] * p["gr"]) * p["Ir"]
    C00 = -2 * p["m2"] * p["l1"] * p["r2"] * s2 * v2
    C01 = -p["m2"] * p["l1"] * p["r2"] * s2 * v2
    C10 = p["m2"] * p["l1"] * p["r2"] * s2 * v1
    s1, s12 = np.sin(q1), np.sin(q1 + q2)
    G0 = -p["m1"] * p["g"] * p["r1"] * s1 - p["m2"] * p["g"] * (p["l1"] * s1 + p["r2"] * s12)
    G1 = -p["m2"] * p["g"] * p["r2"] * s12
    F0 = p["b1"] * v1 + p["cf1"] * _atan(100 * v1, p["cf1"])
    F1 = p["b2"] * v2 + p["cf2"] * _atan(100 * v2, p["cf2"])
    f0 = G0 + tau0 - (C00 * v1 + C01 * v2) - F0
    f1 = G1 + 0.0 - (C10 * v1 + 0.0 * v2) - F1
    r0 = 1.0 / m00
    l = m01 * r0
    r1 = 1.0 / (m11 - l * m01)
    i11 = 1.0 * r1
    i10 = (-l) * r1
    i01 = (0.0 - m01 * i11) * r0
    i00 = (1.0 - m01 * i10) * r0
    return i00 * f0 + i01 * f1, i10 * f0 + i11 * f1


_ATAN = np.frompyfunc(math.atan, 1, 1)


def _atan(x, cf):
    """C'nin atan'i (glibc = math.atan); np.arctan son bitte ondan ayrilabiliyor. cf = 0 olan bolumlerde terim 0 * atan
    oldugu icin hizli np.arctan yeterli (sonuc ayni)."""
    if not np.any(cf != 0):
        return np.arctan(x)
    return _ATAN(x).astype(np.float64)


def rhs_c(x, tau0, p):
    a0, a1 = ivme_c(x, tau0, p)
    return np.stack([x[:, 2], x[:, 3], a0, a1], 1)


def benzet_iz(P, darbe, politika, ters="np", kayit=KAYIT):
    """pendubot_saglam.benzet'in gurultusuz, gecikmesiz, r = 1 hali; P: bolum basina parametre sozlugu listesi,
    darbe: (N, n_darbe) 1. eklem darbesi. Donus: son durum (N, 4), kareler (N, n_kare, 4) [kare 0 = x0, sonra her
    'kayit' adimda], eylemler (N, n_cagri)."""
    DT, TMAX = ps.DT, ps.TMAX
    rhs = ps.rhs if ters == "np" else rhs_c
    N = len(P)
    p = {key: np.array([b[key] for b in P]) for key in P[0]}
    na = n_adim()
    n_darbe = darbe.shape[1]
    r = np.ones(N)
    x = np.zeros((N, 4))
    u_son = np.zeros(N)
    u = np.zeros(N)
    kare = [x.copy()]
    eylem = []
    t = 0.0
    for i in range(na):
        xo = x.copy()
        if i % 5 == 0:
            a = np.asarray(politika(ps.gozlem(xo)))
            eylem.append(a)
            u = TMAX * (a - 4) / 4.0
        nu = u_son + r * (u - u_son)
        nu = nu + 0.0 * np.zeros(N)
        nu = np.clip(nu, -TMAX, TMAX)
        pi_ = int(t / DT)
        if pi_ < n_darbe:
            nu = nu + darbe[:, pi_]
        k1 = rhs(x, nu, p)
        k2 = rhs(x + 0.5 * DT * k1, nu, p)
        k3 = rhs(x + 0.5 * DT * k2, nu, p)
        k4 = rhs(x + DT * k3, nu, p)
        x = x + DT * ((k1 + 2.0 * (k2 + k3) + k4) / 6.0)
        t += DT
        u_son = nu
        if (i + 1) % kayit == 0:
            kare.append(x.copy())
    return x, np.stack(kare, 1), np.stack(eylem, 1)


def uc_y(P0, q):
    """Uc nokta yuksekligi (eksene gore, yukari +): -l1 cos q1 - l2 cos(q1 + q2)."""
    return -P0["l1"] * np.cos(q[..., 0]) - P0["l2"] * np.cos(q[..., 0] + q[..., 1])


def degerlendir(P0, kare, xf, t_p):
    """Bolum basina: once = itmeden once [t_p - 1, t_p - 0.3) s her karede uc nokta yuksekligi >= 0.9 (l1 + l2)
    (train/pendubot.py'nin tepe olcutu; politikalar tepede +-0.4 rad salinarak duruyor, yarismanin aci kutusu bunu
    tutmuyor), dustu = itmeden sonra uc nokta eksenin altina indi, basari = yarisma olcutu (son durum)."""
    tk = np.arange(kare.shape[1]) * KAYIT * ps.DT
    tepe = uc_y(P0, kare) >= 0.9 * (P0["l1"] + P0["l2"])
    once = tepe[:, (tk >= t_p - 1.0 - 1e-9) & (tk < t_p - 0.3)].all(1)
    dustu = (uc_y(P0, kare[:, tk >= t_p]) < 0).any(1)
    return once, dustu, ps.basari(xf)


def senaryolar():
    return [(t_p, s, A) for t_p in T_PL for s in SIG for A in GENLIK]


def model_bolumleri(P0):
    """Yarismanin model bolumleri: (deger, parametre sozlugu) listesi, pendubot_saglam.bolumler sirasiyla."""
    return [(b["deger"], b["p"]) for b in ps.bolumler(P0) if b["olcut"] == "model"]


def is_model(arg):
    ad, ters, j = arg
    os.environ["OMP_NUM_THREADS"] = "1"
    P0 = ps.parametreler()
    P0["m1"] *= 1.0 + j * 1e-12
    M = model_bolumleri(P0)
    D = np.zeros((len(M), len(np.arange(0, ps.TF, ps.DT))))
    xf, _, _ = benzet_iz([p for _, p in M], D, ps.politika_yukle(ad, 0, ON), ters, kayit=10 ** 9)
    return arg, ps.basari(xf)


def model(n_is):
    L = [(ad, ters, j) for ad in (SOL, SAG) for ters in ("np", "c") for j in range(8)]
    t0 = time.time()
    with Pool(n_is) as h:
        R = dict(h.imap_unordered(is_model, L))
    M = model_bolumleri(ps.parametreler())
    say = {ad: np.sum([R[(ad, t, j)] for t in ("np", "c") for j in range(8)], 0) for ad in (SOL, SAG)}
    with open(os.path.join(KOK, "results", "pendubot_demo_model.csv"), "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["sira", "deger", "sol_basari", "sag_basari"])
        for i, (d, _) in enumerate(M):
            w.writerow([i, d, int(say[SOL][i]), int(say[SAG][i])])
    a, b = say[SOL] / 16, say[SAG] / 16
    print(f"{len(L)} olcum, {time.time() - t0:.0f} s; {len(M)} model bolumu, 16 olcum ortalamasi basari: "
          f"{SOL} {a.mean():.3f}, {SAG} {b.mean():.3f}; {SAG} daha iyi {np.sum(b > a)}, esit {np.sum(b == a)}, "
          f"kotu {np.sum(b < a)}; kararli ayrilma (sol 0/16, sag 16/16) {np.sum((say[SOL] == 0) & (say[SAG] == 16))}, "
          f"tersi {np.sum((say[SOL] == 16) & (say[SAG] == 0))}")


def is_(arg):
    ad, ters, j = arg
    os.environ["OMP_NUM_THREADS"] = "1"
    P0 = ps.parametreler()
    P0["m1"] *= 1.0 + j * 1e-12
    S = senaryolar()
    D = np.stack([itme_dizisi(t_p, A, s) for t_p, s, A in S])
    pol = ps.politika_yukle(ad, 0, ON)
    xf, kare, _ = benzet_iz([P0] * len(S), D, pol, ters)
    out = []
    for i, (t_p, s, A) in enumerate(S):
        o, d, b = degerlendir(P0, kare[i:i + 1], xf[i:i + 1], t_p)
        out.append((bool(o[0]), bool(d[0]), bool(b[0])))
    return arg, out


def tara(n_is):
    L = [(ad, ters, j) for ad in (SOL, SAG) for ters in ("np", "c") for j in range(8)]
    t0 = time.time()
    with Pool(n_is) as h:
        R = dict(h.imap_unordered(is_, L))
    print(f"{len(L)} olcum, {time.time() - t0:.0f} s", flush=True)
    S = senaryolar()
    satir = []
    for i, (t_p, s, A) in enumerate(S):
        r = {}
        for ad in (SOL, SAG):
            v = [R[(ad, ters, j)][i] for ters in ("np", "c") for j in range(8)]
            r[ad] = dict(once=sum(x[0] for x in v), dustu=sum(x[1] for x in v), basari=sum(x[2] for x in v))
        satir.append(dict(t_p=t_p, sigma=s, A=A,
                          sol_once=r[SOL]["once"], sol_dustu=r[SOL]["dustu"], sol_basari=r[SOL]["basari"],
                          sag_once=r[SAG]["once"], sag_dustu=r[SAG]["dustu"], sag_basari=r[SAG]["basari"]))
    with open(os.path.join(KOK, "results", "pendubot_demo_tarama.csv"), "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(satir[0]))
        w.writeheader()
        w.writerows(satir)
    tam = lambda r: r["sol_once"] == 16 and r["sag_once"] == 16
    sec = [r for r in satir if tam(r) and r["sol_dustu"] == 16 and r["sag_dustu"] == 0]
    ters_ = [r for r in satir if tam(r) and r["sag_dustu"] == 16 and r["sol_dustu"] == 0]
    M = ["Pendubot demo itme taramasi (train/pendubot_demo.py): sol gurbuz 8 bit 64 s0, sag gurbuz 8 bit 64x32 s0",
         "Her senaryo 16 olcum (m1 * (1 + j 1e-12), j = 0..7; ters matris np ve c). Sayilar 16 uzerinden.",
         f"senaryo {len(satir)}: itme t_p {T_PL} s, sigma {SIG} s, genlik +-0,5..6 Nm",
         f"itmeden once ikisi de tepede (16/16): {sum(tam(r) for r in satir)}", ""]
    for ad, k in ((SOL, "sol"), (SAG, "sag")):
        ok = [r for r in satir if tam(r)]
        M.append(f"{ad:<14} dusmedi 16/16: {sum(r[k + '_dustu'] == 0 for r in ok):3d}  dustu 16/16: "
                 f"{sum(r[k + '_dustu'] == 16 for r in ok):3d}  karisik: {sum(0 < r[k + '_dustu'] < 16 for r in ok):3d}")
    M += ["", f"SECILEBILIR (sol 16/16 duser, sag 16/16 dusmez): {len(sec)}",
          f"TERSI (sag 16/16 duser, sol 16/16 dusmez): {len(ters_)}", ""]
    M.append(f"{'t_p':>4} {'sigma':>5} {'A':>5}  sol once/dustu/basari  sag once/dustu/basari")
    for r in satir:
        isaret = " <- secilebilir" if r in sec else (" <- tersi" if r in ters_ else "")
        M.append(f"{r['t_p']:4.1f} {r['sigma']:5.2f} {r['A']:5.1f}  {r['sol_once']:2d}/{r['sol_dustu']:2d}/"
                 f"{r['sol_basari']:2d}               {r['sag_once']:2d}/{r['sag_dustu']:2d}/{r['sag_basari']:2d}{isaret}")
    metin = "\n".join(M)
    print(metin)
    with open(os.path.join(KOK, "results", "pendubot_demo_ozet.txt"), "w") as f:
        f.write(metin + "\n")


def denetim():
    """benzet_iz(np) = pendubot_saglam.benzet, 50 darbe bolumu, bit bit (gurultu/gecikme yok, r = 1)."""
    P0 = ps.parametreler()
    B = [b for b in ps.bolumler(P0) if b["olcut"] == "darbe"]
    D = np.stack([ps.darbe_dizisi(ps.TF, ps.DT, ps.DARBE["eklem_basina"], ps.DARBE["min_ara"], ps.DARBE["sigma"],
                                  ps.DARBE["genlik"], np.random.RandomState(b["darbe"]))[0][0] for b in B])
    for ad in (SOL, SAG):
        pol = ps.politika_yukle(ad, 0, ON)
        a = ps.benzet(B, pol, 100)
        b, _, _ = benzet_iz([P0] * len(B), D, pol, "np")
        assert np.array_equal(a, b), ad
        c, _, _ = benzet_iz([P0] * len(B), D, pol, "c")
        print(f"{ad}: benzet_iz(np) = benzet {len(B)} darbe bolumu bit bit; basari benzet {ps.basari(a).sum()}, "
              f"ters c {ps.basari(c).sum()} (ayni sonuc {np.sum(ps.basari(a) == ps.basari(c))}/{len(B)})")
        Bm = [b for b in ps.bolumler(P0) if b["olcut"] == "model"]
        a = ps.benzet(Bm, pol, 100)
        b, _, _ = benzet_iz([x["p"] for x in Bm], np.zeros((len(Bm), D.shape[1])), pol, "np")
        assert np.array_equal(a, b), ad + " model"
        print(f"{ad}: benzet_iz(np) = benzet {len(Bm)} model bolumu bit bit; basari {ps.basari(a).sum()}")
    print("DENETIM GECTI")


if __name__ == "__main__":
    pa = argparse.ArgumentParser()
    pa.add_argument("is_", choices=["tara", "model", "denetim"])
    pa.add_argument("--is", dest="n_is", type=int, default=max(1, (os.cpu_count() or 2) - 1))
    a = pa.parse_args()
    if a.is_ == "denetim":
        denetim()
    elif a.is_ == "model":
        model(a.n_is)
    else:
        tara(a.n_is)
