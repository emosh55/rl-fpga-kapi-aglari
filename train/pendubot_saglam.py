"""Pendubot (6 Nm) DAYANIKLILIK: RealAIGym yarismasinin dayaniklilik olcutleri; ayni izgaralar, basari olcutu ve puan.
Kaynak (double_pendulum 1e8544e, BSD-3): leaderboard/pendubot/robustness_v2/benchmark_controller.py (izgaralar) ve
sim_parameters.py (model_1.0, Ir/b/cf sifir, 6 Nm, RK4 dt 0.002, 10 s, x0 = 0), src/python/double_pendulum/
analysis/benchmark.py (bolumler, basari), simulation/simulation.py (olcum, motor, darbe, adim sirasi),
simulation/perturbations.py (darbe dizisi), analysis/benchmark_scores.py + robustness_v2/create_leaderboard.py (puan).
Paketin benzetimcisi bolumleri tek tek ve yavas oynatir; burada butun bolumler numpy ile birlikte oynatilir. Her adimda
paketle ayni sira:
  olcum      x_olc = x(n adim once) + N(0, sigma_olc), n = int(gecikme / dt) + 1 (n <= 1: simdiki durum)
  denetleyici  a = politika(gozlem(x_olc)), u = 6 (a - 4) / 4    [--hz 100: her 5 adimda bir cagri, arada tutulur]
  motor      u' = u_son + r (u - u_son); u' += N(0, sigma_u); [-6, 6] kirpma; sonra darbe eklenir (u_son = son u')
  fizik      RK4 dt 0.002, paketin formulleri ve islem sirasi; pendubot B = [[1, 0], [0, 0]] (2. eklemdeki darbe etkisiz)
  basari     yalnizca son durum: |q1 mod 2pi - pi| < .35, |sar(q2)| < .35, |q1'| < 1, |q2'| < 1
Puan: olcut basina basari orani (gurultulu olcutlerde sigma basina 10 tekrarin cogunlugu), genel = 6 olcutun ortalamasi.
Rastgelelik: her bolumun kendi tohumu var; butun aglar ayni gurultu ve darbeleri gorur (ortak rastgele sayilar).
Kontrol hizi: --hz 100 (egitim ve kart hizi; ana sonuc) ve/veya 500 (paketin yaptigi gibi her adimda cagri).
Kullanim: python train/pendubot_saglam.py [--hz 100 500] [--is 8] [--aglar usta K-64_b8_m ...] [--tohum 0 1 2 3 4]
  -> results/pendubot_saglam.csv, results/pendubot_saglam/<ag>_<hz>.json, results/pendubot_saglam_ozet.txt
--dogrula KLASOR: ayni denetleyiciyle paketin kendi benzetimcisi (KLASOR = double_pendulum deposu) ve bu dosya;
  rastgelesiz bolumler (model, tork tepkisi, gecikme) + paketin rastgele akisiyla birkac gurultulu ve darbeli bolum."""
import argparse, csv, json, os, sys, time
from multiprocessing import Pool
import numpy as np

KOK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
sys.path.insert(0, os.path.join(KOK, "train"))
sys.path.insert(0, os.path.join(KOK, "gen"))

DT, TF, TMAX, N_VAR = 0.002, 10.0, 6.0, 21
EPS = (0.35, 0.35, 1.0, 1.0)
TEKRAR = 10                                   # benchmark() varsayilani (benchmark_controller.py vermiyor)
DARBE = dict(tekrar=50, eklem_basina=3, min_ara=1.0, sigma=(0.05, 0.1), genlik=(0.5, 5.0))
OLCUTLER = ["model", "olcum_gurultusu", "tork_gurultusu", "tork_tepkisi", "gecikme", "darbe"]
MPAR = ["Ir", "m1r1", "I1", "b1", "cf1", "m2r2", "m2", "I2", "b2", "cf2"]
AGLAR = ["usta", "K-lin_b8_m", "K-16_b8_m", "K-32_b8_m", "K-64_b8_m", "K-16x16_b8_m", "K-32x32_b8_m", "K-64x64_b8_m",
         "K-16_b0", "K-64_b0", "K-32x32_b0"]


def parametreler():
    """data/pendubot_param.json (model_1.1 = yarisma benzetiminin model_1.0'i, Ir/b/cf sifirlanmis)."""
    p = json.load(open(os.path.join(KOK, "data", "pendubot_param.json")))
    assert p["Ir"] == 0 and p["b1"] == p["b2"] == p["cf1"] == p["cf2"] == 0
    return {k: float(p[k]) for k in ("m1", "m2", "l1", "l2", "r1", "r2", "I1", "I2", "b1", "b2", "cf1", "cf2", "g",
                                     "Ir", "gr")}


def par_listesi(x0, lo, hi, n):  # paketin analysis/utils.py get_par_list'i
    if x0 != 0:
        if n % 2 == 0:
            n = n + 1
        li = np.linspace(lo, hi, n)
    else:
        li = np.linspace(0, hi, n)
    return li * x0


def darbe_dizisi(tmax, dt, n_per_joint, min_t_dist, sigma_minmax, amplitude_min_max, rs):
    """Paketin simulation/perturbations.py get_random_gauss_perturbation_array'i; rs = np.random.RandomState
    (paketle ayni cagri sirasi: rand, shuffle, rand, uniform)."""
    n = 2 * n_per_joint
    wiggle_room = (tmax - (n + 1) * min_t_dist) / n
    mu = []
    for i in range(n):
        if i == 0:
            mu.append(min_t_dist + rs.rand() * wiggle_room)
        else:
            mu.append(mu[-1] + min_t_dist + rs.rand() * wiggle_room)
    rs.shuffle(mu)
    mu = np.reshape(mu, (2, n_per_joint))
    sigma = sigma_minmax[0] + rs.rand(2, n_per_joint) * (sigma_minmax[1] - sigma_minmax[0])
    amp_range = amplitude_min_max[1] - amplitude_min_max[0]
    amplitudes = rs.uniform(-amp_range, amp_range, size=(2, n_per_joint))
    amplitudes += amplitude_min_max[0] * np.sign(amplitudes)
    t = np.arange(0, tmax, dt)
    out = []
    for j in range(2):
        g = [amplitudes[j][i] * np.exp(-np.power(t - mu[j][i], 2.0) / (2 * sigma[j][i] ** 2.0))
             for i in range(len(mu[j]))]
        out.append(np.sum(g, axis=0))
    return np.asarray(out), mu, sigma, amplitudes


def bolumler(P0):
    """Butun dayaniklilik bolumleri (benchmark_controller.py izgaralari). Her biri: olcut, deger, parametreler,
    sigma_olc, sigma_u, r, gecikme, darbe tohumu, gurultu tohumu."""
    B = []
    temel = dict(sig_olc=0.0, sig_u=0.0, r=1.0, gecikme=0.0, darbe=None, tohum=None)
    m1, m2 = P0["m1"], P0["m2"]
    lst = {"Ir": np.linspace(0.0, 1e-4, N_VAR), "m1r1": par_listesi(m1 * P0["r1"], .75, 1.25, N_VAR),
           "I1": par_listesi(P0["I1"], .75, 1.25, N_VAR), "b1": np.linspace(-0.1, 0.1, N_VAR),
           "cf1": np.linspace(-0.2, 0.2, N_VAR), "m2r2": par_listesi(m2 * P0["r2"], .75, 1.25, N_VAR),
           "m2": par_listesi(m2, .75, 1.25, N_VAR), "I2": par_listesi(P0["I2"], .75, 1.25, N_VAR),
           "b2": np.linspace(-0.1, 0.1, N_VAR), "cf2": np.linspace(-0.2, 0.2, N_VAR)}
    for mp in MPAR:
        for v in lst[mp]:
            p = dict(P0)
            if mp == "m1r1":
                p["r1"] = v / m1
            elif mp == "m2r2":
                p["r2"] = v / m2
            else:
                p[mp] = float(v)
            B.append(dict(temel, olcut="model", deger=f"{mp}={v:.6g}", p=p))
    for i, s in enumerate(np.linspace(0.0, 0.5, N_VAR)):
        for k in range(TEKRAR):
            B.append(dict(temel, olcut="olcum_gurultusu", deger=f"{s:.4g}", p=P0, sig_olc=float(s), tohum=1000 + 100 * i + k))
    for i, s in enumerate(np.linspace(0.0, 1.1, N_VAR)):
        for k in range(TEKRAR):
            B.append(dict(temel, olcut="tork_gurultusu", deger=f"{s:.4g}", p=P0, sig_u=float(s), tohum=5000 + 100 * i + k))
    for r in np.linspace(0.1, 2.0, N_VAR):
        B.append(dict(temel, olcut="tork_tepkisi", deger=f"{r:.4g}", p=P0, r=float(r)))
    for d in np.linspace(0.0, 0.04, N_VAR):
        B.append(dict(temel, olcut="gecikme", deger=f"{d:.4g}", p=P0, gecikme=float(d)))
    for k in range(DARBE["tekrar"]):
        B.append(dict(temel, olcut="darbe", deger=str(k), p=P0, darbe=9000 + k))
    return B


def gozlem(x):
    """train/pendubot.py obs_of ile ayni (cos/sin float64'te, sonra float32)."""
    return np.stack([np.cos(x[:, 0]), np.sin(x[:, 0]), np.cos(x[:, 1]), np.sin(x[:, 1]), x[:, 2], x[:, 3]],
                    1).astype(np.float32)


def ivme(x, tau0, p):
    """Paketin model/plant.py forward_dynamics'i (UnderactuatedLecture formulleri), bolumler boyunca vektorel.
    p: her parametre (N,) dizisi. tau0: 1. eklem torku (pendubot: B tau = [tau0, 0])."""
    q1, q2, v1, v2 = x[:, 0], x[:, 1], x[:, 2], x[:, 3]
    c2, s2 = np.cos(q2), np.sin(q2)
    m00 = p["I1"] + p["I2"] + p["m2"] * p["l1"] ** 2.0 + 2 * p["m2"] * p["l1"] * p["r2"] * c2 + p["gr"] ** 2.0 * p["Ir"] + p["Ir"]
    m01 = p["I2"] + p["m2"] * p["l1"] * p["r2"] * c2 - p["gr"] * p["Ir"]
    m11 = p["I2"] + p["gr"] ** 2.0 * p["Ir"]
    C00 = -2 * p["m2"] * p["l1"] * p["r2"] * s2 * v2
    C01 = -p["m2"] * p["l1"] * p["r2"] * s2 * v2
    C10 = p["m2"] * p["l1"] * p["r2"] * s2 * v1
    s1, s12 = np.sin(q1), np.sin(q1 + q2)
    G0 = -p["m1"] * p["g"] * p["r1"] * s1 - p["m2"] * p["g"] * (p["l1"] * s1 + p["r2"] * s12)
    G1 = -p["m2"] * p["g"] * p["r2"] * s12
    F0 = p["b1"] * v1 + p["cf1"] * np.arctan(100 * v1)
    F1 = p["b2"] * v2 + p["cf2"] * np.arctan(100 * v2)
    f0 = G0 + tau0 - (C00 * v1 + C01 * v2) - F0
    f1 = G1 + 0.0 - (C10 * v1 + 0.0 * v2) - F1
    M = np.empty((len(x), 2, 2))
    M[:, 0, 0], M[:, 0, 1], M[:, 1, 0], M[:, 1, 1] = m00, m01, m01, m11
    Mi = np.linalg.inv(M)
    return Mi[:, 0, 0] * f0 + Mi[:, 0, 1] * f1, Mi[:, 1, 0] * f0 + Mi[:, 1, 1] * f1


def rhs(x, tau0, p):
    a0, a1 = ivme(x, tau0, p)
    return np.stack([x[:, 2], x[:, 3], a0, a1], 1)


def benzet(B, politika, hz, akis=None):
    """B: bolum listesi. politika: (n, 6) float32 -> (n,) eylem. akis: dogrulama icin bolum basina hazir
    (z_olc (adim, 2), z_u (adim,), darbe (adim,)) uclusu (paketin np.random akisindan). Son durumlar (N, 4)."""
    N = len(B)
    k = {100: 5, 500: 1}[hz]
    p = {key: np.array([b["p"][key] for b in B]) for key in B[0]["p"]}
    sig_olc = np.array([b["sig_olc"] for b in B])
    sig_u = np.array([b["sig_u"] for b in B])
    r = np.array([b["r"] for b in B])
    n_gec = np.array([int(b["gecikme"] / DT) + 1 for b in B])
    n_adim = 0
    t = 0.0
    while t < TF:      # paketle ayni adim sayisi (t kayan noktada birikir)
        t += DT
        n_adim += 1
    # gurultu ve darbe dizileri (bolum basina kendi tohumu; dogrulamada paketin akisi)
    z_olc = np.zeros((N, n_adim, 2))
    z_u = np.zeros((N, n_adim))
    darbe = np.zeros((N, int(round(TF / DT)) + 2))
    n_darbe = len(np.arange(0, TF, DT))
    for i, b in enumerate(B):
        if akis is not None and akis[i] is not None:
            zo, zu, d = akis[i]
            z_olc[i], z_u[i] = zo[:n_adim], zu[:n_adim]
            if d is not None:
                darbe[i, :len(d)] = d
            continue
        if b["tohum"] is not None:
            g = np.random.default_rng(b["tohum"])
            if b["sig_olc"]:
                z_olc[i] = g.standard_normal((n_adim, 2))
            if b["sig_u"]:
                z_u[i] = g.standard_normal(n_adim)
        if b["darbe"] is not None:
            d, *_ = darbe_dizisi(TF, DT, DARBE["eklem_basina"], DARBE["min_ara"], DARBE["sigma"], DARBE["genlik"],
                                 np.random.RandomState(b["darbe"]))
            darbe[i, :d.shape[1]] = d[0]
    G = int(n_gec.max())
    gecmis = np.zeros((G + 1, N, 4))   # halka: son G + 1 durum (x_values)
    x = np.zeros((N, 4))
    gecmis[0] = x
    n_kayit = 1
    u_son = np.zeros(N)
    u = np.zeros(N)
    t = 0.0
    for i in range(n_adim):
        # olcum (get_measurement)
        xo = x.copy()
        gm = n_gec > 1
        if gm.any():
            geri = np.minimum(n_gec[gm], n_kayit)          # x_values[max(-n, -len)]
            xo[gm] = gecmis[(n_kayit - geri) % (G + 1), np.nonzero(gm)[0]]
        xo[:, 2:] = xo[:, 2:] + sig_olc[:, None] * z_olc[:, i]
        # denetleyici
        if i % k == 0:
            a = np.asarray(politika(gozlem(xo)))
            u = TMAX * (a - 4) / 4.0
        # motor (get_real_applied_u)
        nu = u_son + r * (u - u_son)
        nu = nu + sig_u * z_u[:, i]
        nu = np.clip(nu, -TMAX, TMAX)
        pi_ = int(t / DT)
        if pi_ < n_darbe:
            nu = nu + darbe[:, pi_]
        # fizik (runge_integrator + step)
        k1 = rhs(x, nu, p)
        k2 = rhs(x + 0.5 * DT * k1, nu, p)
        k3 = rhs(x + 0.5 * DT * k2, nu, p)
        k4 = rhs(x + DT * k3, nu, p)
        x = x + DT * ((k1 + 2.0 * (k2 + k3) + k4) / 6.0)
        t += DT
        gecmis[n_kayit % (G + 1)] = x
        n_kayit += 1
        u_son = nu
    return x


def basari(xf):
    """benchmark.py check_goal_success (epsilon, check_only_final_state), wrap_angles_top ile."""
    y0 = xf[:, 0] % (2 * np.pi)
    y1 = (xf[:, 1] + np.pi) % (2 * np.pi) - np.pi
    return (np.abs(y0 - np.pi) < EPS[0]) & (np.abs(y1) < EPS[1]) & (np.abs(xf[:, 2]) < EPS[2]) & (np.abs(xf[:, 3]) < EPS[3])


def puanlar(B, ok):
    """benchmark_scores.py: model/tepki/gecikme/darbe = basari orani; gurultuler = sigma basina tekrar cogunlugu (> .5)."""
    out = {}
    for o in OLCUTLER:
        idx = [i for i, b in enumerate(B) if b["olcut"] == o]
        if o in ("olcum_gurultusu", "tork_gurultusu"):
            degerler = list(dict.fromkeys(B[i]["deger"] for i in idx))
            out[o] = float(np.mean([np.mean([ok[i] for i in idx if B[i]["deger"] == d]) > 0.5 for d in degerler]))
        else:
            out[o] = float(np.mean([ok[i] for i in idx]))
    out["genel"] = float(np.mean([out[o] for o in OLCUTLER]))
    return out


GOREV = {"pendubot_t6": "PendubotT6-v0", "pendubot_t6r": "PendubotT6R-v0", "pendubot_t6r5": "PendubotT6R5-v0"}   # ag on eki -> ustanin gorevi


def politika_yukle(ad, tohum, on="pendubot_t6"):
    if ad == "usta":
        import torch
        torch.set_num_threads(1)
        from collect_thresholds import load_expert, expert_probs
        model, vn = load_expert(GOREV[on], 0)
        return lambda X: expert_probs(model, vn, X).argmax(1)
    import gen_klasik_c as gkc
    d = json.load(open(os.path.join(KOK, "data", "klasik", f"{on}_{ad}_s{tohum}.json")))
    if d["bits"]:
        P = gkc.plan(d)
        return lambda X: np.argmax(gkc.forward_int(P, gkc.quant_input(d, X)), 1)
    return lambda X: np.argmax(gkc.forward_float(d, gkc.quant_input(d, X)), 1)


def is_(arg):
    ad, tohum, hz, on = arg
    t0 = time.time()
    P0 = parametreler()
    B = bolumler(P0)
    pol = politika_yukle(ad, tohum, on)
    xf = benzet(B, pol, hz)
    ok = basari(xf)
    xn = benzet([dict(B[0], p=P0, olcut="nominal", deger="")], pol, hz)    # nominal (x0 = 0, bozulmasiz)
    pu = puanlar(B, ok)
    kimlik = "usta" if ad == "usta" else f"{ad}_s{tohum}"
    klasor = os.path.join(KOK, "results", "pendubot_saglam" + ek_of(on))
    os.makedirs(klasor, exist_ok=True)
    with open(os.path.join(klasor, f"{kimlik}_{hz}hz.json"), "w") as f:
        json.dump({"ag": kimlik, "hz": hz, "puan": pu, "nominal_basari": bool(basari(xn)[0]),
                   "degerler": {o: [b["deger"] for b in B if b["olcut"] == o] for o in OLCUTLER},
                   "basari": {o: "".join("1" if ok_ else "0" for b, ok_ in zip(B, ok) if b["olcut"] == o)
                              for o in OLCUTLER}}, f)
    return kimlik, ad, tohum, hz, pu, bool(basari(xn)[0]), round(time.time() - t0, 1)


def ek_of(on):
    """Cikti dosyasi eki: nominal ogrenciler '' (results/pendubot_saglam*), gurbuz egitilenler '_t6r'."""
    return "" if on == "pendubot_t6" else "_" + on.split("_", 1)[1]


def ozet(satirlar, on="pendubot_t6"):
    import collections
    g = collections.defaultdict(list)
    for s in satirlar:
        g[(s["ag_turu"], s["hz"])].append(s)
    y = ["Pendubot 6 Nm dayaniklilik (train/pendubot_saglam.py): RealAIGym robustness_v2 olcutleri ve puani"
         + ("" if on == "pendubot_t6" else f"; aglar {on} (rastgele bozulmali ortamda egitildi, train/pendubot_dr.py)"),
         "Her hucre tohum ortalamasi (usta: tek); genel = 6 olcutun ortalamasi; nominal = bozulmasiz x0 = 0 bolumu basarili",
         ""]
    for hz in sorted({s["hz"] for s in satirlar}):
        y.append(f"Kontrol {hz} Hz" + (" (egitim ve kart hizi)" if hz == 100 else " (paket gibi her benzetim adiminda cagri)"))
        y.append(f"{'ag':<14} {'tohum':>5} {'nominal':>8} " + " ".join(f"{o[:9]:>9}" for o in OLCUTLER) + f" {'genel':>7} {'min':>6}")
        for ad in AGLAR:
            v = g.get((ad, hz))
            if not v:
                continue
            gen = [s["genel"] for s in v]
            y.append(f"{ad:<14} {len(v):>5} {sum(s['nominal'] for s in v):>5}/{len(v):<2} "
                     + " ".join(f"{np.mean([s[o] for s in v]):9.3f}" for o in OLCUTLER) + f" {np.mean(gen):7.3f} {min(gen):6.3f}")
        y.append("")
    return "\n".join(y)


def main():
    pa = argparse.ArgumentParser()
    pa.add_argument("--hz", type=int, nargs="+", default=[100, 500])
    pa.add_argument("--is", dest="n_is", type=int, default=max(1, min(12, (os.cpu_count() or 2) // 2)))
    pa.add_argument("--aglar", nargs="+", default=AGLAR)
    pa.add_argument("--tohum", type=int, nargs="+", default=[0, 1, 2, 3, 4])
    pa.add_argument("--on", default="pendubot_t6", choices=list(GOREV), help="ag on eki (pendubot_t6r = gurbuz egitim)")
    pa.add_argument("--dogrula", default="", help="double_pendulum deposu: paketle karsilastirma")
    pa.add_argument("--dogrula_ag", default="K-64_b8_m_s0")
    a = pa.parse_args()
    if a.dogrula:
        return dogrula(a.dogrula, a.dogrula_ag, a.hz)
    os.environ.setdefault("OMP_NUM_THREADS", "1")
    isler = [(ad, 0 if ad == "usta" else s, hz, a.on) for hz in a.hz for ad in a.aglar
             for s in ([0] if ad == "usta" else a.tohum)]
    t0 = time.time()
    satirlar = []
    with Pool(a.n_is) as havuz:
        for kimlik, ad, tohum, hz, pu, nom, sure in havuz.imap_unordered(is_, isler):
            satirlar.append(dict(ag=kimlik, ag_turu=ad, tohum=tohum, hz=hz, nominal=nom, **pu))
            print(f"{kimlik:<20} {hz} Hz  genel {pu['genel']:.3f}  nominal {'E' if nom else 'H'}  ({sure} s, toplam "
                  f"{time.time() - t0:.0f} s)", flush=True)
    satirlar.sort(key=lambda s: (s["hz"], AGLAR.index(s["ag_turu"]) if s["ag_turu"] in AGLAR else 99, s["tohum"]))
    ek = ek_of(a.on)
    with open(os.path.join(KOK, "results", f"pendubot_saglam{ek}.csv"), "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(satirlar[0]))
        w.writeheader()
        w.writerows(satirlar)
    metin = ozet(satirlar, a.on)
    print(metin)
    with open(os.path.join(KOK, "results", f"pendubot_saglam{ek}_ozet.txt"), "w") as f:
        f.write(metin + "\n")


class PaketDenetleyici:
    """Paketin Simulator'u icin: her get_control_output cagrisinda (benzetim adimi) olcumu alir; 100 Hz'de 5 cagride
    bir yeni eylem hesaplar, arada tutar (bizim benzet() ile ayni)."""
    def __init__(self, pol, hz):
        self.pol, self.k = pol, {100: 5, 500: 1}[hz]
        self.reset()

    def reset(self):
        self.n, self.u = 0, 0.0

    def init(self):
        self.reset()

    def get_control_output(self, x, t=None):
        if self.n % self.k == 0:
            a = int(np.asarray(self.pol(gozlem(np.asarray(x, dtype=float)[None])))[0])
            self.u = TMAX * (a - 4) / 4.0
        self.n += 1
        return np.array([self.u, 0.0])


def dogrula(depo, ag, hzler):
    """Paketin benzetimcisiyle karsilastirma: ayni bolumler, ayni denetleyici. Rastgele bolumlerde paketin np.random
    akisi bolum oncesi tohumlanir ve ayni akis bizim benzetime verilir (adim basina 10 normal: olcum 4, tork 2, surec 4)."""
    sys.path.insert(0, os.path.join(depo, "src", "python"))
    from double_pendulum.model.model_parameters import model_parameters
    from double_pendulum.model.plant import DoublePendulumPlant
    from double_pendulum.simulation.simulation import Simulator
    from double_pendulum.simulation.perturbations import get_random_gauss_perturbation_array
    from double_pendulum.analysis.benchmark import benchmarker
    yol = os.path.join(depo, "data", "system_identification", "identified_parameters", "design_C.1", "model_1.0",
                       "model_parameters.yml")
    mp = model_parameters(filepath=yol)
    mp.set_torque_limit([6.0, 0.0]); mp.set_motor_inertia(0.0); mp.set_damping([0.0, 0.0]); mp.set_cfric([0.0, 0.0])
    P0 = parametreler()
    ayni = dict(m1=mp.m[0], m2=mp.m[1], l1=mp.l[0], l2=mp.l[1], r1=mp.r[0], r2=mp.r[1], I1=mp.I[0], I2=mp.I[1],
                g=mp.g, gr=mp.gr)
    for k_, v in ayni.items():
        assert abs(P0[k_] - v) <= 1e-12 * max(1, abs(v)), (k_, P0[k_], v)
    print("parametreler paketle ayni (model_1.0, Ir/b/cf sifir)")
    # darbe dizisi ayni mi
    for s in range(3):
        np.random.seed(s); A = get_random_gauss_perturbation_array(TF, DT, 3, 1.0, [0.05, 0.1], [0.5, 5.0])[0]
        B_ = darbe_dizisi(TF, DT, 3, 1.0, (0.05, 0.1), (0.5, 5.0), np.random.RandomState(s))[0]
        assert np.array_equal(A, B_), "darbe dizisi farkli"
    print("darbe dizisi paketle birebir ayni (3 tohum)")
    ben = benchmarker(controller=None, x0=[0.0] * 4, dt=DT, t_final=TF, goal=[np.pi, 0, 0, 0], epsilon=list(EPS),
                      check_only_final_state=True, integrator="runge_kutta")
    ben.set_model_parameter(model_pars=mp)
    pol = politika_yukle(ag.rsplit("_s", 1)[0], int(ag.rsplit("_s", 1)[1]))
    Bt = bolumler(P0)
    sec = [i for i, b in enumerate(Bt) if b["olcut"] in ("model", "tork_tepkisi", "gecikme")]
    rnd = []   # (bolum indeksi, paket tohumu)
    for o, adet in (("olcum_gurultusu", 6), ("tork_gurultusu", 6), ("darbe", 6)):
        idx = [i for i, b in enumerate(Bt) if b["olcut"] == o]
        rnd += [(i, 777 + j) for j, i in enumerate(idx[len(idx) // 2:][:adet])]
    for hz in hzler:
        t0 = time.time()
        paket_son, paket_ok = {}, {}
        for i in sec + [i for i, _ in rnd]:
            b = Bt[i]
            p = b["p"]
            plant = DoublePendulumPlant(mass=[p["m1"], p["m2"]], length=[p["l1"], p["l2"]], com=[p["r1"], p["r2"]],
                                        damping=[p["b1"], p["b2"]], gravity=p["g"], coulomb_fric=[p["cf1"], p["cf2"]],
                                        inertia=[p["I1"], p["I2"]], motor_inertia=p["Ir"], torque_limit=[6.0, 0.0])
            sim = Simulator(plant=plant)
            sim.set_measurement_parameters(meas_noise_sigmas=[0.0, 0.0, b["sig_olc"], b["sig_olc"]],
                                           delay=b["gecikme"], delay_mode="posvel" if b["gecikme"] else "None")
            sim.set_motor_parameters(u_noise_sigmas=[b["sig_u"], 0.0], u_responsiveness=b["r"])
            tohum = dict(rnd).get(i)
            if tohum is not None:
                np.random.seed(tohum)
                if b["darbe"] is not None:
                    pa_ = get_random_gauss_perturbation_array(TF, DT, 3, 1.0, [0.05, 0.1], [0.5, 5.0])[0]
                    sim.set_disturbances(pa_)
            den = PaketDenetleyici(pol, hz)
            T, X, U = sim.simulate(t0=0.0, x0=[0.0] * 4, tf=TF, dt=DT, controller=den, integrator="runge_kutta")
            paket_son[i] = np.asarray(X[-1])
            paket_ok[i] = bool(ben.check_goal_success(np.asarray(X)))
        # bizim benzetim: ayni bolumler; rastgele olanlara paketin akisi
        akis = []
        idx_hep = sec + [i for i, _ in rnd]
        n_adim = len(T) - 1
        for i in idx_hep:
            tohum = dict(rnd).get(i)
            if tohum is None:
                akis.append(None)
                continue
            np.random.seed(tohum)
            d = None
            if Bt[i]["darbe"] is not None:
                d = get_random_gauss_perturbation_array(TF, DT, 3, 1.0, [0.05, 0.1], [0.5, 5.0])[0][0]
            Z = np.random.standard_normal((n_adim, 10))   # adim basina: olcum 4, tork 2, surec 4 (paketin sirasi)
            akis.append((Z[:, 2:4], Z[:, 4], d))
        Bs = [Bt[i] for i in idx_hep]
        xf = benzet(Bs, pol, hz, akis=akis)
        ok = basari(xf)
        esit = sum(ok[j] == paket_ok[i] for j, i in enumerate(idx_hep))
        fark = np.array([np.abs(xf[j] - paket_son[i]).max() for j, i in enumerate(idx_hep)])
        print(f"\n{ag} {hz} Hz: {len(idx_hep)} bolum ({len(sec)} rastgelesiz + {len(rnd)} paket akisli), "
              f"basari ayni {esit}/{len(idx_hep)}, son durum birebir ayni {int((fark == 0).sum())}, "
              f"en buyuk fark {fark.max():.3g}, medyan {np.median(fark):.3g} ({time.time() - t0:.0f} s)")
        for j, i in enumerate(idx_hep):
            if ok[j] != paket_ok[i]:
                print(f"  farkli: {Bt[i]['olcut']} {Bt[i]['deger']}: biz {ok[j]}, paket {paket_ok[i]}, son fark {fark[j]:.3g}")
        print(f"  paket basari {sum(paket_ok.values())}/{len(paket_ok)}, biz {int(ok.sum())}/{len(ok)}")


if __name__ == "__main__":
    main()
