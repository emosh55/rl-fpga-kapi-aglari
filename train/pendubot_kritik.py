"""Pendubot kritik karar teshisi (plan adim 3): ogrencinin basarisizligi birkac kritik karardan mi geliyor?

Soru: ogrencinin (varsayilan 8 bit 128, gurbuz) usta ile ayristigi bir TEK karari ustanin eylemiyle degistirmek, kesin
basarisiz bir bolumu kurtariyor mu? Kurtariyorsa hangi kararlar, ve bunlar ucuz bir olcuyle (ustanin log-olasilik
farki) bulunabiliyor mu? Bulunabiliyorsa kritiklik agirlikli DAgger denenir (VIPER, Bastani 2018; AggreVaTe, Ross ve
Bagnell 2014).

Kaos sorunu: robustness_v2 yalnizca son durumu sayiyor ve puan kayan nokta duzeyinde kaotik (train/pendubot_gurultu.py:
m1'deki 1e-12'lik degisim bolumlerin ~%24'unu ceviriyor). Bu yuzden
  - yalnizca KESIN basarisiz bolumler (gurultu kosusunun N olcumunun hepsinde basarisiz) dallandirilir;
  - her dal noktasinda iki degisiklik yapilir: U = ustanin eylemi, Y = ayni buyuklukte TERS yonde degisiklik
    (a_ogr + (a_ogr - a_usta)); Y bir plasebo: ayni buyuklukte bir sarsinti. Kritik karar varsa U, Y'den cok kurtarir.
  - Y [0, 8] disina tasan noktalar ikisinden de cikarilir.
Dal, bolumu bastan, ayni gurultu ve darbelerle yeniden oynatir; yalnizca d. kararda eylem degisir (karar 10 ms tutulur).
Denetim: rastgele noktalarda eylemi ogrencinin kendi eylemiyle "degistiren" dallar ana kosunun son durumunu bit bit
vermeli (toplu oynatma bolum sirasindan etkilenmiyor).

  python train/pendubot_kritik.py                  # K-128_b8_m, 5 tohum, 100 Hz; usta data/experts/ altinda olmali
  -> results/pendubot_kritik.csv (dal noktalari), results/pendubot_kritik_ozet.txt
"""
import argparse, csv, os, sys, time
from multiprocessing import Pool
import numpy as np

KOK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
sys.path.insert(0, os.path.join(KOK, "train"))
sys.path.insert(0, os.path.join(KOK, "gen"))
import pendubot_saglam as ps
import pendubot_hiz as ph

K = 5               # 100 Hz: her 5 benzetim adiminda bir karar
PARCA = 1200        # bir iste en cok bu kadar dal


class Kayit:
    """Politikayi sarar: her karar cagrisinda gozlemi ve eylemi saklar."""
    def __init__(self, pol):
        self.pol, self.X, self.A = pol, [], []

    def __call__(self, X):
        a = np.asarray(self.pol(X))
        self.X.append(np.array(X, dtype=np.float32))
        self.A.append(a.astype(np.int8))
        return a


class Degistir:
    """Politikayi sarar: satir i'de yalnizca d[i]. kararda eylemi a[i] yapar."""
    def __init__(self, pol, d, a):
        self.pol, self.d, self.a, self.n = pol, d, a, 0

    def __call__(self, X):
        a = np.asarray(self.pol(X)).copy()
        m = self.d == self.n
        a[m] = self.a[m]
        self.n += 1
        return a


def ana_is(arg):
    on, ad, tohum = arg
    os.environ["OMP_NUM_THREADS"] = "1"
    B = ps.bolumler(ps.parametreler())
    kay = Kayit(ps.politika_yukle(ad, tohum, on))
    xf, st = ph.benzet2(B, kay, K, iz=True)
    return tohum, xf, np.stack(kay.X), np.stack(kay.A), st


def dal_is(arg):
    on, ad, tohum, satir, d, a = arg
    os.environ["OMP_NUM_THREADS"] = "1"
    B = ps.bolumler(ps.parametreler())
    Bd = [B[i] for i in satir]
    xf = ph.benzet2(Bd, Degistir(ps.politika_yukle(ad, tohum, on), d, a), K)
    return tohum, satir, d, a, xf


def main():
    pa = argparse.ArgumentParser()
    pa.add_argument("--on", default="pendubot_t6r")
    pa.add_argument("--ag", default="K-128_b8_m")
    pa.add_argument("--tohum", type=int, nargs="+", default=[0, 1, 2, 3, 4])
    pa.add_argument("--gurultu", default="results/pendubot_gurultu_bolum.npz")
    pa.add_argument("--m", type=int, default=10, help="kesin basarisiz bolum basina en cok dal noktasi")
    pa.add_argument("--denetim", type=int, default=40, help="tohum basina bos dal (denetim)")
    pa.add_argument("--is", dest="n_is", type=int, default=max(1, (os.cpu_count() or 2) - 1))
    pa.add_argument("--usta_yok", action="store_true", help="usta etiketleri yerine rastgele (yalnizca boru denemesi)")
    a = pa.parse_args()
    os.environ.setdefault("OMP_NUM_THREADS", "1")
    t0 = time.time()
    G = np.load(os.path.join(KOK, a.gurultu))
    B = ps.bolumler(ps.parametreler())
    olcut = np.array([b["olcut"] for b in B])
    if not a.usta_yok:
        import torch
        torch.set_num_threads(max(1, os.cpu_count() or 1))
        from collect_thresholds import load_expert, expert_probs
        model, vn = load_expert(ps.GOREV[a.on], 0)

    with Pool(a.n_is) as havuz:
        ANA = {t: r for t, *r in havuz.imap_unordered(ana_is, [(a.on, a.ag, s) for s in a.tohum])}
    print(f"ana kosular bitti ({time.time() - t0:.0f} s)", flush=True)

    rng = np.random.default_rng(12345)
    isler, NOKTA, OZ = [], {}, {}
    for s in a.tohum:
        xf, X, A, st = ANA[s]
        ok0 = ps.basari(xf)
        okG = G[f"{a.ag}|s{s}|100|ok"]
        assert (okG[0] == ok0).all(), f"s{s}: ana kosu gurultu kosusunun j=0 sonucunu vermiyor"
        n_dec, N = A.shape
        if a.usta_yok:
            Pu = rng.dirichlet(np.ones(9), size=(n_dec * N)).astype(np.float32)
        else:
            Pu = expert_probs(model, vn, X.reshape(-1, X.shape[-1])).astype(np.float32)
        Pu = Pu.reshape(n_dec, N, -1)
        Au = Pu.argmax(-1)
        lp = np.log(np.maximum(Pu, 1e-12))
        bosluk = np.take_along_axis(lp, Au[..., None], -1)[..., 0] - np.take_along_axis(lp, A[..., None].astype(int), -1)[..., 0]
        kesin_bas = ~okG.any(0)
        tepe_t = st["ilk_tepe"]
        OZ[s] = dict(ok=ok0, okG=okG, kesin_bas=kesin_bas, ayrisma=(Au != A), st=st, A=A, Au=Au)
        Y = 2 * A.astype(int) - Au
        gecerli = (Au != A) & (Y >= 0) & (Y <= 8)
        for i in np.nonzero(kesin_bas)[0]:
            dd = np.nonzero(gecerli[:, i])[0]
            if len(dd) == 0:
                continue
            for d in rng.choice(dd, size=min(a.m, len(dd)), replace=False):
                faz = "tepe" if (not np.isnan(tepe_t[i]) and d * K * ps.DT >= tepe_t[i]) else "salinim"
                NOKTA[(s, i, int(d))] = dict(tohum=s, bolum=int(i), olcut=olcut[i], karar=int(d), t=round(d * K * ps.DT, 3),
                                             faz=faz, a_ogr=int(A[d, i]), a_usta=int(Au[d, i]), a_ters=int(Y[d, i]),
                                             bosluk=round(float(bosluk[d, i]), 4))
        # denetim: rastgele bolum ve kararda ogrencinin kendi eylemi
        di = rng.integers(0, N, a.denetim)
        dd = rng.integers(0, n_dec, a.denetim)
        L = [(i, d, A[d, i], "denetim") for i, d in zip(di, dd)]
        L += [(n["bolum"], n["karar"], n["a_usta"], "U") for k_, n in NOKTA.items() if k_[0] == s]
        L += [(n["bolum"], n["karar"], n["a_ters"], "Y") for k_, n in NOKTA.items() if k_[0] == s]
        for j in range(0, len(L), PARCA):
            p = L[j:j + PARCA]
            isler.append(((a.on, a.ag, s, np.array([q[0] for q in p]), np.array([q[1] for q in p]),
                           np.array([q[2] for q in p])), [q[3] for q in p]))
    print(f"{len(NOKTA)} dal noktasi, {sum(len(t) for _, t in isler)} dal, {len(isler)} is", flush=True)

    denetim_hata = 0
    with Pool(a.n_is) as havuz:
        for n_bit, (s, satir, d, ak, xf) in enumerate(havuz.imap(dal_is, [arg for arg, _ in isler])):
            tur = isler[n_bit][1]
            ok = ps.basari(xf)
            for q, (i, dd, aa) in enumerate(zip(satir, d, ak)):
                if tur[q] == "denetim":
                    if not (xf[q] == ANA[s][0][i]).all():
                        denetim_hata += 1
                else:
                    NOKTA[(s, int(i), int(dd))][f"kurtardi_{tur[q]}"] = int(ok[q])
            print(f"  is {n_bit + 1}/{len(isler)} ({time.time() - t0:.0f} s)", flush=True)

    R = list(NOKTA.values())
    with open(os.path.join(KOK, "results", "pendubot_kritik.csv"), "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(R[0]))
        w.writeheader()
        w.writerows(R)
    M = ozet(a, R, OZ, olcut, denetim_hata)
    print(M)
    with open(os.path.join(KOK, "results", "pendubot_kritik_ozet.txt"), "w") as f:
        f.write(M + "\n")


def oran(x):
    x = np.asarray(x)
    return f"{x.mean():.3f} ({int(x.sum())}/{len(x)})" if len(x) else "-"


def ozet(a, R, OZ, olcut, denetim_hata):
    M = [f"Pendubot kritik karar teshisi (train/pendubot_kritik.py): {a.on} {a.ag}, tohum {a.tohum}, 100 Hz"
         + ("  [USTA YOK: rastgele etiket, yalnizca boru denemesi]" if a.usta_yok else ""),
         f"denetim (bos dallar ana kosunun son durumunu bit bit veriyor mu): {'GECTI' if denetim_hata == 0 else f'{denetim_hata} HATA'}",
         ""]
    M.append("1. Bolum siniflari (gurultu kosusunun N olcumune gore) ve ayrisma orani (ogrenci != usta, karar basina)")
    M.append(f"{'tohum':>5} {'basari j=0':>10} {'kesin bas.':>10} {'piyango':>8} {'kesin bsz':>9} "
             f"{'hic tepe':>8} {'tepede dustu':>12} {'tepede kaldi':>12} {'ayrisma':>8}")
    for s, o in OZ.items():
        kb = o["kesin_bas"]
        piy = o["okG"].any(0) & ~o["okG"].all(0)
        hic = np.isnan(o["st"]["ilk_tepe"]) & kb
        kaldi = (o["st"]["tepe_son5"] >= 0.9) & kb
        dustu = kb & ~hic & ~kaldi
        M.append(f"{'s' + str(s):>5} {o['ok'].mean():10.3f} {o['okG'].all(0).mean():10.3f} {piy.mean():8.3f} "
                 f"{kb.mean():9.3f} {hic.sum():8d} {dustu.sum():12d} {kaldi.sum():12d} {o['ayrisma'].mean():8.3f}")
    M.append("  kesin bsz alt siniflari: hic tepe = aci kutusuna hic girmedi; tepede kaldi = son 5 s'nin >= %90'i aci "
             "kutusunda (ama sonda hiz kutusu disinda); tepede dustu = digerleri")
    M.append("")
    M.append("2. Kesin basarisiz bolumlerde tek karar degisikligi: U = ustanin eylemi, Y = ters yonde ayni buyukluk")
    U = np.array([r["kurtardi_U"] for r in R], dtype=bool)
    Yk = np.array([r["kurtardi_Y"] for r in R], dtype=bool)
    yalniz_u, yalniz_y = int((U & ~Yk).sum()), int((Yk & ~U).sum())
    M.append(f"  hepsi: U kurtardi {oran(U)}, Y kurtardi {oran(Yk)}; yalniz U {yalniz_u}, yalniz Y {yalniz_y} "
             f"(isaret testi p = {isaret_p(yalniz_u, yalniz_y):.2g})")
    gruplar = [("faz", lambda r: r["faz"]), ("olcut", lambda r: r["olcut"]),
               ("|a_usta - a_ogr|", lambda r: str(abs(r["a_usta"] - r["a_ogr"])))]
    bos = np.array([r["bosluk"] for r in R])
    q = np.quantile(bos, [1 / 3, 2 / 3])
    gruplar.append(("usta log-olasilik farki (ucte bir)",
                    lambda r: "dusuk" if r["bosluk"] <= q[0] else ("orta" if r["bosluk"] <= q[1] else "yuksek")))
    for ad, f in gruplar:
        M.append(f"  {ad}:")
        for g in sorted(set(f(r) for r in R)):
            ss = [r for r in R if f(r) == g]
            u = np.array([r["kurtardi_U"] for r in ss]); y = np.array([r["kurtardi_Y"] for r in ss])
            M.append(f"    {g:<16} n {len(ss):5d}  U {oran(u):<20} Y {oran(y):<20} U-Y {u.mean() - y.mean():+.3f}")
    M.append(f"  log-olasilik farki ucte bir sinirlari: {q[0]:.3f}, {q[1]:.3f}")
    # bolum duzeyi: en az bir U dali kurtaran kesin basarisiz bolum orani
    bol = {}
    for r in R:
        bol.setdefault((r["tohum"], r["bolum"]), []).append(r)
    bu = np.mean([any(x["kurtardi_U"] for x in v) for v in bol.values()])
    by = np.mean([any(x["kurtardi_Y"] for x in v) for v in bol.values()])
    M.append(f"  bolum duzeyi ({len(bol)} kesin basarisiz bolum, bolum basina <= {a.m} nokta): en az bir U dali kurtardi "
             f"{bu:.3f}, en az bir Y dali kurtardi {by:.3f}")
    M.append("")
    M.append("Okuma: U ~ Y ise basarisizlik tek tek kararlardan degil kaotik/surekli bir kusurdan (ornegin tepede gevsek "
             "dengeleme) geliyor; kritiklik agirlikli DAgger beklenmez. U >> Y ve fark log-olasilik farkiyla artiyorsa "
             "bu fark DAgger orneklerine agirlik olarak denenir.")
    return "\n".join(M)


def isaret_p(n1, n2):
    """Iki yonlu isaret testi (binom, p = .5)."""
    from math import comb
    n = n1 + n2
    if n == 0:
        return 1.0
    k = min(n1, n2)
    p = sum(comb(n, i) for i in range(k + 1)) / 2 ** n
    return min(1.0, 2 * p)


if __name__ == "__main__":
    main()
