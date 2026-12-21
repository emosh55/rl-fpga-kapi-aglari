"""Pendubot (6 Nm) KONTROL HIZI TANISI: gurbuz egitilen politikalar neden 500 Hz'de cokuyor (docs/pendubot_sonuc.md,
gurbuz egitim bolumu, bulgu 3)? On tahmin: docs/pendubot_hiz_tahmin.md (kosudan once).
Benzetim train/pendubot_saglam.py'nin benzet'i ile ayni (yarisma robustness_v2 bolumleri, olcutleri ve puani); farklar:
  k       denetleyici her k benzetim adiminda (dt 0.002) bir cagrilir: 5 = 100 Hz, 4 = 125, 3 = 167, 2 = 250, 1 = 500
  ek_gec  denetleyicinin olcumune EK gecikme (benzetim adimi; bolumun kendi gecikmesine eklenir)
  ort     motora giden komut son 'ort' denetleyici komutunun ortalamasi (1 = yok)
k = 5 ve k = 1 (ek_gec = 0, ort = 1) pendubot_saglam.benzet ile bit bit ayni olmali; betik once bunu denetler.
Deneyler:
  E1 hiz taramasi: k = 5, 4, 3, 2, 1; usta, float 64, 8 bit 64x64; nominal ve gurbuz egitim (ogrenciler 5 tohum)
  E2 500 Hz'de mudahale: ek gecikme 2 ve 4 adim (4 ve 8 ms), komut ortalamasi 5; gurbuz usta, gurbuz float 64 ve 64x64,
     karsilastirma icin nominal usta
  E3 davranis: bozulmasiz x0 = 0 bolumunde (yarismanin 'nominal'i) 100 ve 500 Hz'de basari, tepeye ilk varis, son 5 s'de
     tepede gecen oran, eylem degisim sikligi (saniyede), ortalama |eylem farki|, uc eylem (0 ya da 8) orani
Kullanim: python train/pendubot_hiz.py [--is 8] [--tohum 0 1 2 3 4]
  -> results/pendubot_hiz.csv, results/pendubot_hiz_davranis.csv, results/pendubot_hiz_ozet.txt
Ek kontrol (2026-11-27): python train/pendubot_hiz.py --ek_kontrol [K-64x32_b8_m ...]
  yalnizca gurbuz (100 Hz'de egitilen) ogrenciler, 5 tohum: 100 Hz, 500 Hz, 500 Hz +4 ms, 500 Hz +8 ms
  -> results/pendubot_hiz_ek.csv, results/pendubot_hiz_ek_ozet.txt (100/500 Hz sutunlari pendubot_saglam_t6r ile
  ayni olmali; ozet bunu denetler)"""
import argparse, collections, csv, os, sys, time
from multiprocessing import Pool
import numpy as np

KOK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
sys.path.insert(0, os.path.join(KOK, "train"))
sys.path.insert(0, os.path.join(KOK, "gen"))
import pendubot_saglam as ps

K_HZ = {5: 100, 4: 125, 3: 167, 2: 250, 1: 500}
AGLAR = ["usta", "K-64_b0", "K-64x64_b8_m"]
ONLER = ["pendubot_t6", "pendubot_t6r"]
ON_AD = {"pendubot_t6": "nominal", "pendubot_t6r": "gurbuz"}


def tepede(x):
    """Basari olcutunun aci kismi (hizlar haric)."""
    y0 = x[:, 0] % (2 * np.pi)
    y1 = (x[:, 1] + np.pi) % (2 * np.pi) - np.pi
    return (np.abs(y0 - np.pi) < ps.EPS[0]) & (np.abs(y1) < ps.EPS[1])


def benzet2(B, politika, k, ek_gec=0, ort=1, iz=False):
    """pendubot_saglam.benzet + k, ek_gec, ort. iz=True: bolum basina davranis istatistikleri de doner."""
    DT, TF, TMAX = ps.DT, ps.TF, ps.TMAX
    N = len(B)
    p = {key: np.array([b["p"][key] for b in B]) for key in B[0]["p"]}
    sig_olc = np.array([b["sig_olc"] for b in B])
    sig_u = np.array([b["sig_u"] for b in B])
    r = np.array([b["r"] for b in B])
    n_gec = np.array([int(b["gecikme"] / DT) + 1 for b in B]) + ek_gec
    n_adim = 0
    t = 0.0
    while t < TF:
        t += DT
        n_adim += 1
    z_olc = np.zeros((N, n_adim, 2))
    z_u = np.zeros((N, n_adim))
    darbe = np.zeros((N, int(round(TF / DT)) + 2))
    n_darbe = len(np.arange(0, TF, DT))
    for i, b in enumerate(B):
        if b["tohum"] is not None:
            g = np.random.default_rng(b["tohum"])
            if b["sig_olc"]:
                z_olc[i] = g.standard_normal((n_adim, 2))
            if b["sig_u"]:
                z_u[i] = g.standard_normal(n_adim)
        if b["darbe"] is not None:
            d, *_ = ps.darbe_dizisi(TF, DT, ps.DARBE["eklem_basina"], ps.DARBE["min_ara"], ps.DARBE["sigma"],
                                    ps.DARBE["genlik"], np.random.RandomState(b["darbe"]))
            darbe[i, :d.shape[1]] = d[0]
    G = int(n_gec.max())
    gecmis = np.zeros((G + 1, N, 4))
    x = np.zeros((N, 4))
    gecmis[0] = x
    n_kayit = 1
    u_son = np.zeros(N)
    u = np.zeros(N)
    son_u = collections.deque(maxlen=ort)
    a_once = None
    st = dict(cagri=0, degisim=np.zeros(N), fark=np.zeros(N), uc=np.zeros(N), ilk_tepe=np.full(N, np.nan),
              tepe_son5=np.zeros(N))
    t = 0.0
    for i in range(n_adim):
        xo = x.copy()
        gm = n_gec > 1
        if gm.any():
            geri = np.minimum(n_gec[gm], n_kayit)
            xo[gm] = gecmis[(n_kayit - geri) % (G + 1), np.nonzero(gm)[0]]
        xo[:, 2:] = xo[:, 2:] + sig_olc[:, None] * z_olc[:, i]
        if i % k == 0:
            a = np.asarray(politika(ps.gozlem(xo)))
            if ort == 1:
                u = TMAX * (a - 4) / 4.0
            else:
                son_u.append(TMAX * (a - 4) / 4.0)
                u = np.mean(np.stack(son_u), 0)
            if iz:
                st["cagri"] += 1
                st["uc"] += (a == 0) | (a == 8)
                if a_once is not None:
                    st["degisim"] += a != a_once
                    st["fark"] += np.abs(a - a_once)
                a_once = a
        nu = u_son + r * (u - u_son)
        nu = nu + sig_u * z_u[:, i]
        nu = np.clip(nu, -TMAX, TMAX)
        pi_ = int(t / DT)
        if pi_ < n_darbe:
            nu = nu + darbe[:, pi_]
        k1 = ps.rhs(x, nu, p)
        k2 = ps.rhs(x + 0.5 * DT * k1, nu, p)
        k3 = ps.rhs(x + 0.5 * DT * k2, nu, p)
        k4 = ps.rhs(x + DT * k3, nu, p)
        x = x + DT * ((k1 + 2.0 * (k2 + k3) + k4) / 6.0)
        t += DT
        gecmis[n_kayit % (G + 1)] = x
        n_kayit += 1
        u_son = nu
        if iz:
            tp = tepede(x)
            yeni = np.isnan(st["ilk_tepe"]) & tp
            st["ilk_tepe"][yeni] = (i + 1) * DT
            if i >= n_adim - int(round(5.0 / DT)):
                st["tepe_son5"] += tp
    if iz:
        n5 = int(round(5.0 / DT))
        sure = n_adim * DT
        return x, dict(degisim_hz=st["degisim"] / sure, ort_fark=st["fark"] / max(st["cagri"] - 1, 1),
                       uc_oran=st["uc"] / max(st["cagri"], 1), ilk_tepe=st["ilk_tepe"], tepe_son5=st["tepe_son5"] / n5)
    return x


def denetim():
    """benzet2(k = 5 / 1) == pendubot_saglam.benzet(100 / 500 Hz), bit bit, butun bolumlerde (gurbuz float 64 s0)."""
    B = ps.bolumler(ps.parametreler())
    pol = ps.politika_yukle("K-64_b0", 0, "pendubot_t6r")
    for k, hz in ((5, 100), (1, 500)):
        a, b = benzet2(B, pol, k), ps.benzet(B, pol, hz)
        assert np.array_equal(a, b), f"benzet2 k={k} pendubot_saglam.benzet {hz} Hz ile ayni degil"
    print(f"DENETIM GECTI: benzet2 k=5 / k=1 = pendubot_saglam.benzet 100 / 500 Hz, {len(B)} bolum bit bit", flush=True)


def is_(arg):
    deney, on, ad, tohum, k, ek_gec, ort = arg
    os.environ["OMP_NUM_THREADS"] = "1"
    t0 = time.time()
    P0 = ps.parametreler()
    pol = ps.politika_yukle(ad, tohum, on)
    if deney == "E3":
        Bn = [dict(ps.bolumler(P0)[0], p=P0, olcut="nominal", deger="")]
        xf, st = benzet2(Bn, pol, k, iz=True)
        sat = dict(deney=deney, on=ON_AD[on], ag=ad, tohum=tohum, k=k, hz=K_HZ[k],
                   basari=int(ps.basari(xf)[0]), **{a: round(float(v[0]), 4) for a, v in st.items()})
        return sat, time.time() - t0
    B = ps.bolumler(P0)
    ok = ps.basari(benzet2(B, pol, k, ek_gec, ort))
    pu = ps.puanlar(B, ok)
    sat = dict(deney=deney, on=ON_AD[on], ag=ad, tohum=tohum, k=k, hz=K_HZ[k], ek_gec_ms=2 * ek_gec, ort=ort,
               **{o: round(pu[o], 4) for o in ps.OLCUTLER + ["genel"]})
    return sat, time.time() - t0


def isler_of(tohumlar):
    tl = lambda ad: [0] if ad == "usta" else tohumlar
    L = [("E1", on, ad, s, k, 0, 1) for k in K_HZ for on in ONLER for ad in AGLAR for s in tl(ad)]
    for ad in AGLAR:
        for s in tl(ad):
            for ek, o in ((2, 1), (4, 1), (0, 5)):
                L.append(("E2", "pendubot_t6r", ad, s, 1, ek, o))
    for ek, o in ((2, 1), (4, 1), (0, 5)):
        L.append(("E2", "pendubot_t6", "usta", 0, 1, ek, o))
    L += [("E3", on, ad, s, k, 0, 1) for k in (5, 1) for on in ONLER for ad in AGLAR for s in tl(ad)]
    return L


EK_AGLAR = ["K-64_b8_m", "K-128_b8_m", "K-64x32_b8_m"]


def ek_isler(tohumlar, aglar):
    L = []
    for ad in aglar:
        for s in tohumlar:
            L.append(("E1", "pendubot_t6r", ad, s, 5, 0, 1))
            L += [("E1" if ek == 0 else "E2", "pendubot_t6r", ad, s, 1, ek, 1) for ek in (0, 2, 4)]
    return L


def ek_ozet(R, aglar):
    import glob, json
    y = ["Pendubot ek kontrol (train/pendubot_hiz.py --ek_kontrol): 100 Hz'de gurbuz egitilen ogrenciler, 500 Hz'de olcume",
         "ek gecikme. genel = yarisma robustness_v2 puani; tohum ortalamasi (en kotu tohum)", "",
         f"{'ag':<14} {'100 Hz':>14} {'500 Hz':>14} {'500 +4 ms':>14} {'500 +8 ms':>14}"]
    g = collections.defaultdict(list)
    for r in R:
        g[(r["ag"], r["hz"], r["ek_gec_ms"])].append(r)
    kosul = ((100, 0), (500, 0), (500, 4), (500, 8))
    for ad in aglar:
        y.append(f"{ad:<14} " + " ".join(
            f"{np.mean([r['genel'] for r in g[(ad, hz, e)]]):7.3f} ({min(r['genel'] for r in g[(ad, hz, e)]):.3f})"
            for hz, e in kosul))
    y += ["", "Tohum basina genel puan (100 / 500 / +4 / +8 ms)"]
    for ad in aglar:
        for s in sorted({r["tohum"] for r in R if r["ag"] == ad}):
            v = [[r["genel"] for r in g[(ad, hz, e)] if r["tohum"] == s][0] for hz, e in kosul]
            y.append(f"  {ad:<14} s{s}  " + "  ".join(f"{x:.3f}" for x in v))
    # 100 ve 500 Hz (ek gecikme yok) pendubot_saglam_t6r'nin kayitli sonuclariyla ayni olmali
    fark = 0
    for f in glob.glob(os.path.join(KOK, "results", "pendubot_saglam_t6r", "*hz.json")):
        d = json.load(open(f))
        ad, s = d["ag"].rsplit("_s", 1) if d["ag"] != "usta" else ("usta", "0")
        v = [r for r in g[(ad, d["hz"], 0)] if r["tohum"] == int(s)]
        if v:
            fark += abs(v[0]["genel"] - round(d["puan"]["genel"], 4)) > 1e-4
    y += ["", f"Kayitli pendubot_saglam_t6r sonuclariyla karsilastirma (100 ve 500 Hz): {'AYNI' if not fark else f'{fark} FARKLI'}"]
    return "\n".join(y)


def ozet(R, D):
    y = ["Pendubot kontrol hizi tanisi (train/pendubot_hiz.py); on tahmin docs/pendubot_hiz_tahmin.md",
         "genel = yarisma robustness_v2 puani (6 olcut ortalamasi); ogrenciler tohum ortalamasi, usta tek", ""]
    g = collections.defaultdict(list)
    for r in R:
        g[(r["deney"], r["on"], r["ag"], r["k"], r["ek_gec_ms"], r["ort"])].append(r)
    y.append("E1. Hiz taramasi, genel puan")
    y.append(f"{'ag':<14} {'egitim':<8} " + " ".join(f"{str(K_HZ[k]) + ' Hz':>8}" for k in K_HZ))
    for on in ONLER:
        for ad in AGLAR:
            y.append(f"{ad:<14} {ON_AD[on]:<8} " + " ".join(
                f"{np.mean([r['genel'] for r in g[('E1', ON_AD[on], ad, k, 0, 1)]]):8.3f}" for k in K_HZ))
    y.append("")
    y.append("E1. Olcut basina, gurbuz egitim, 100 ve 500 Hz")
    y.append(f"{'ag':<14} {'Hz':>4} " + " ".join(f"{o[:9]:>9}" for o in ps.OLCUTLER))
    for ad in AGLAR:
        for k in (5, 1):
            v = g[("E1", "gurbuz", ad, k, 0, 1)]
            y.append(f"{ad:<14} {K_HZ[k]:>4} " + " ".join(f"{np.mean([r[o] for r in v]):9.3f}" for o in ps.OLCUTLER))
    y.append("")
    y.append("E2. 500 Hz'de mudahale, genel puan (yok = E1 500 Hz)")
    y.append(f"{'ag':<14} {'egitim':<8} {'yok':>7} {'+4 ms':>7} {'+8 ms':>7} {'ort 5':>7}   (100 Hz)")
    for on, ad in [("pendubot_t6", "usta")] + [("pendubot_t6r", a) for a in AGLAR]:
        e = ON_AD[on]
        hucre = [g[("E1", e, ad, 1, 0, 1)], g[("E2", e, ad, 1, 4, 1)], g[("E2", e, ad, 1, 8, 1)], g[("E2", e, ad, 1, 0, 5)]]
        y.append(f"{ad:<14} {e:<8} " + " ".join(f"{np.mean([r['genel'] for r in v]):7.3f}" for v in hucre)
                 + f"   ({np.mean([r['genel'] for r in g[('E1', e, ad, 5, 0, 1)]]):.3f})")
    y.append("")
    y.append("E3. Bozulmasiz x0 = 0 bolumu (tohum ortalamasi; basari = basarili tohum sayisi)")
    y.append(f"{'ag':<14} {'egitim':<8} {'Hz':>4} {'basari':>7} {'ilk tepe s':>10} {'son 5 s tepede':>15} "
             f"{'degisim/s':>10} {'ort |fark|':>10} {'uc eylem':>9}")
    h = collections.defaultdict(list)
    for r in D:
        h[(r["on"], r["ag"], r["k"])].append(r)
    for on in ONLER:
        for ad in AGLAR:
            for k in (5, 1):
                v = h[(ON_AD[on], ad, k)]
                it = [r["ilk_tepe"] for r in v if r["ilk_tepe"] == r["ilk_tepe"]]
                y.append(f"{ad:<14} {ON_AD[on]:<8} {K_HZ[k]:>4} {sum(r['basari'] for r in v):>4}/{len(v):<2} "
                         f"{(np.mean(it) if it else float('nan')):10.2f} {np.mean([r['tepe_son5'] for r in v]):15.3f} "
                         f"{np.mean([r['degisim_hz'] for r in v]):10.1f} {np.mean([r['ort_fark'] for r in v]):10.2f} "
                         f"{np.mean([r['uc_oran'] for r in v]):9.3f}")
    return "\n".join(y)


def main():
    pa = argparse.ArgumentParser()
    pa.add_argument("--is", dest="n_is", type=int, default=max(1, min(12, (os.cpu_count() or 2) // 2)))
    pa.add_argument("--tohum", type=int, nargs="+", default=[0, 1, 2, 3, 4])
    pa.add_argument("--yalniz_denetim", action="store_true")
    pa.add_argument("--ek_kontrol", nargs="*", default=None, help="yalnizca ek kontrol; ag adlari (bos = EK_AGLAR)")
    a = pa.parse_args()
    os.environ.setdefault("OMP_NUM_THREADS", "1")
    denetim()
    if a.yalniz_denetim:
        return
    ek = a.ek_kontrol is not None
    aglar = (a.ek_kontrol or EK_AGLAR) if ek else None
    L = ek_isler(a.tohum, aglar) if ek else isler_of(a.tohum)
    print(f"{len(L)} is, ayni anda {a.n_is}", flush=True)
    R, D = [], []
    t0 = time.time()
    with Pool(a.n_is) as havuz:
        for sat, sure in havuz.imap_unordered(is_, L):
            (D if sat["deney"] == "E3" else R).append(sat)
            ana = f"genel {sat['genel']:.3f}" if "genel" in sat else f"basari {sat['basari']}"
            print(f"{sat['deney']} {sat['on']:<8} {sat['ag']:<14} s{sat['tohum']} {sat['hz']:>3} Hz "
                  f"{('+' + str(sat.get('ek_gec_ms', 0)) + ' ms ') if sat.get('ek_gec_ms') else ''}"
                  f"{('ort ' + str(sat['ort']) + ' ') if sat.get('ort', 1) > 1 else ''}{ana}  ({sure:.0f} s, toplam "
                  f"{time.time() - t0:.0f} s)", flush=True)
    if ek:
        R.sort(key=lambda r: (r["ag"], r["tohum"], r["hz"], r["ek_gec_ms"]))
        with open(os.path.join(KOK, "results", "pendubot_hiz_ek.csv"), "w", newline="") as f:
            w = csv.DictWriter(f, fieldnames=list(R[0]))
            w.writeheader()
            w.writerows(R)
        metin = ek_ozet(R, aglar)
        print(metin)
        with open(os.path.join(KOK, "results", "pendubot_hiz_ek_ozet.txt"), "w") as f:
            f.write(metin + "\n")
        return
    for yol, sat in (("pendubot_hiz.csv", R), ("pendubot_hiz_davranis.csv", D)):
        sat.sort(key=lambda r: tuple(str(r[c]) for c in ("deney", "on", "ag", "k", "tohum")))
        with open(os.path.join(KOK, "results", yol), "w", newline="") as f:
            w = csv.DictWriter(f, fieldnames=list(sat[0]))
            w.writeheader()
            w.writerows(sat)
    metin = ozet(R, D)
    print(metin)
    with open(os.path.join(KOK, "results", "pendubot_hiz_ozet.txt"), "w") as f:
        f.write(metin + "\n")


if __name__ == "__main__":
    main()
