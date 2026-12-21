"""Pendubot demo kart programinin veri basligi: gen/out/pbdemo/pb_demo_data.h (sw/pb_demo.c icin).
Senaryolar (kartta bu sirayla, her biri iki politikayla):
  0..143    tek itme (train/pendubot_demo.py senaryolar()), sira np.random.default_rng(SIRA_TOHUM).permutation ile
            sabit; sonuca bakilmadan (demo sayfasindaki "It" dugmesi bu sirayla oynatir)
  144..353  yarismanin 210 model bolumu (pendubot_saglam.bolumler sirasi), itme yok
Bulut beklentisi: results/pendubot_demo_tarama.csv ve results/pendubot_demo_model.csv'deki 16 olcumde basari sayisi.
Once: python train/pendubot_demo.py tara; python train/pendubot_demo.py model
Kullanim: python gen/gen_pb_demo.py [--out gen/out/pbdemo]"""
import argparse, csv, json, os, sys
import numpy as np

KOK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
sys.path.insert(0, os.path.join(KOK, "train"))
import pendubot_saglam as ps
import pendubot_demo as pd

SIRA_TOHUM = 20261129
KAYIT_KART = 20          # 25 Hz kare
PAR = ["m1", "m2", "l1", "l2", "r1", "r2", "I1", "I2", "b1", "b2", "cf1", "cf2", "g", "Ir", "gr"]   # pb_demo_fizik.h


def senaryo_tablosu():
    """[(tur, ad, p, (t_p, sigma, A), bek_sol, bek_sag)]: kartin kosacagi sira."""
    P0 = ps.parametreler()
    S = pd.senaryolar()
    sira = np.random.default_rng(SIRA_TOHUM).permutation(len(S))
    tar = {(float(r["t_p"]), float(r["sigma"]), float(r["A"])): r
           for r in csv.DictReader(open(os.path.join(KOK, "results", "pendubot_demo_tarama.csv")))}
    out = []
    for k in sira:
        t_p, s, A = S[k]
        r = tar[(t_p, s, A)]
        out.append(("itme", f"t={t_p:g} s, sigma={s:g} s, A={A:g} Nm", P0, (t_p, s, A), int(r["sol_basari"]),
                    int(r["sag_basari"])))
    mod = list(csv.DictReader(open(os.path.join(KOK, "results", "pendubot_demo_model.csv"))))
    M = pd.model_bolumleri(P0)
    assert len(mod) == len(M) == 210
    for (d, p), r in zip(M, mod):
        assert r["deger"] == d
        out.append(("model", d, p, (0.0, 1.0, 0.0), int(r["sol_basari"]), int(r["sag_basari"])))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="gen/out/pbdemo")
    a = ap.parse_args()
    T = senaryo_tablosu()
    os.makedirs(a.out, exist_ok=True)
    n_itme = sum(t[0] == "itme" for t in T)
    na = pd.n_adim()
    nd = len(np.arange(0, ps.TF, ps.DT))
    L = ["/* Otomatik uretildi: gen/gen_pb_demo.py. Elle degistirmeyin. */",
         "#ifndef PB_DEMO_DATA_H", "#define PB_DEMO_DATA_H", "#include <stdint.h>",
         f"#define PBD_NS {len(T)}", f"#define PBD_N_ITME {n_itme}", f"#define PBD_NADIM {na}",
         f"#define PBD_NDARBE {nd}", f"#define PBD_KAYIT {KAYIT_KART}", f"#define PBD_NKARE {1 + na // KAYIT_KART}",
         f"#define PBD_SIRA_TOHUM {SIRA_TOHUM}",
         "/* parametreler: m1 m2 l1 l2 r1 r2 I1 I2 b1 b2 cf1 cf2 g Ir gr (tam deger, onaltilik) */",
         "static const double pbd_par[PBD_NS][15] = {"]
    L += ["    {" + ", ".join(float(t[2][k]).hex() for k in PAR) + "}," for t in T]
    L += ["};", "/* itme: t_p, sigma, A (A = 0: itme yok) */", "static const double pbd_itm[PBD_NS][3] = {"]
    L += ["    {" + ", ".join(float(v).hex() for v in t[3]) + "}," for t in T]
    L += ["};", "/* bulut beklentisi: 16 olcumde basari sayisi (sol 64, sag 64x32) */",
          "static const uint8_t pbd_bek[PBD_NS][2] = {"]
    L += ["    " + ", ".join(f"{{{t[4]}, {t[5]}}}" for t in T[i:i + 12]) + "," for i in range(0, len(T), 12)]
    L += ["};", "#endif", ""]
    yol = os.path.join(a.out, "pb_demo_data.h")
    open(yol, "w").write("\n".join(L))
    json.dump([dict(tur=t[0], ad=t[1], itme=list(t[3]), bek_sol=t[4], bek_sag=t[5]) for t in T],
              open(os.path.join(a.out, "senaryolar.json"), "w"), ensure_ascii=False, indent=0)
    bs = np.array([t[4] for t in T]) / 16
    bg = np.array([t[5] for t in T]) / 16
    print(f"{yol}: {len(T)} senaryo ({n_itme} itme + {len(T) - n_itme} model), {na} adim, {1 + na // KAYIT_KART} kare; "
          f"bulut basari itme {bs[:n_itme].mean():.3f} / {bg[:n_itme].mean():.3f}, model {bs[n_itme:].mean():.3f} / "
          f"{bg[n_itme:].mean():.3f}")


if __name__ == "__main__":
    main()
