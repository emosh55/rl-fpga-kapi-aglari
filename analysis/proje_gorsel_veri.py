"""Proje gorsellestirme sayfasinin verisi (demo/proje/veri.json) ve tarayici motorunun denetim vektorleri.
  python analysis/proje_gorsel_veri.py
Aglar repodaki dosyalardan (data/nets, data/klasik), sureler kart kayitlarindan (results/*.csv, docs/*_sonuc.md).
demo/proje/denetim.json: her ag icin rastgele gozlemler ve Python'un eylemi (gen/ref.py, gen/gen_klasik_c.py);
gen/check_proje_motor.js tarayici motorunun ayni eylemi verdigini denetler."""
import csv, json, os, sys
import numpy as np

KOK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
os.chdir(KOK)
sys.path.insert(0, "gen")
sys.path.insert(0, "analysis")
import ref, gen_klasik_c as gkc
import gecikme_dayaniklilik as gd

KAPI = {"cp_kapi": "data/nets/cartpole_G-2x32_k16_tau3_s0.json", "ac_kapi": "data/nets/acrobot_G-2x48_k16_tau3_s0.json"}
KLASIK = {"cp_lin": "data/klasik/cartpole_K-lin_b4_s0.json", "ac_lin": "data/klasik/acrobot_K-lin_b4_s0.json",
          "pb_64": "data/klasik/pendubot_t6r_K-64_b8_m_s0.json", "pb_6432": "data/klasik/pendubot_t6r_K-64x32_b8_m_s0.json"}


def f32(a):
    return [float(np.float32(v)) for v in np.ravel(a)]


def kapi_ag(yol):
    n = ref.load_net(yol)
    used = None
    return dict(tur="kapi", net_id=n["net_id"], D=n["encoding"]["obs_dim"], K=n["encoding"]["thresholds_per_dim"],
                T=f32(n["_T"]), katman=[np.asarray(l, dtype=int).tolist() for l in n["_L"]],
                eylem=n["output"]["num_actions"], grup=n["output"]["group_size"])


def klasik_ag(yol):
    d = json.load(open(yol))
    P = gkc.plan(d)
    kat = []
    for p in P:
        k = dict(W=p["W"].tolist(), B=p["B"].tolist(), sh_acc=int(p["sh_acc"]), sh_b=int(p["sh_b"]), relu=bool(p["relu"]))
        if p["relu"]:
            k.update(s=int(p["F"] - p["Fo"]), amax=int(p["amax"]))
        kat.append(k)
    return dict(tur="klasik", net_id=d["net_id"], bits=d["bits"], mac=d["macs"], mu=f32(d["input"]["mu"]),
                sd=f32(d["input"]["std"]), lo=gkc.IN_LO, hi=gkc.IN_HI, katman=kat), d


def tohumlar(onek):
    """results/<onek>_s<n>.json -> test_norm listesi (tohum sirasiyla)"""
    import glob
    return [round(json.load(open(f))["test_norm"], 4) for f in sorted(glob.glob("results/%s_s[0-9].json" % onek))]


def arm_sureleri_tum():
    """(gorev, net_id) -> (ARM karar ns, kapi sayisi ya da None, yol). Kart kayitlari, -O2."""
    S = {}
    for r in csv.DictReader(open("results/klasik_arm_2026-11-20.csv")):
        S[(r["task"], r["net_id"])] = (float(r["arm_karar_ns"]), None, "skaler")
    for l in open("results/m2_termo_2026-11-20.csv").read().splitlines():
        p = l.split(",")
        if p[0] in ("cartpole", "acrobot") and len(p) == 8:      # IP satiri: ARM karari sayim termometresiyle
            S[(p[0], p[1])] = (float(p[6]), None, "skaler")
        elif p[0] in ("cartpole", "acrobot") and len(p) == 7:    # yalnizca ARM agi
            S[(p[0], p[1])] = (float(p[4]), int(p[2]), "skaler")
    for l in open("results/m3_lunar_2026-11-20.csv").read().split("# -O3")[0].splitlines():
        p = l.split(",")
        if p[0] == "ip" and p[1] == "lunarlander":
            S[("lunarlander", p[2])] = (float(p[10]), int(p[3]), "skaler")
        elif p[0] == "arm" and p[1] == "lunarlander":
            S[("lunarlander", p[2])] = (float(p[5]), int(p[3]), "skaler")
    t = open("results/pb_arm_2026-11-27.txt").read()
    for l in t.split("CSV_BASLA")[1].split("CSV_BITTI")[0].splitlines():
        p = l.split(",")
        if p[0] == "karar" and p[4] == "neon":
            S[("pendubot", p[1])] = (float(p[5]), None, "neon")
    return S


def cirak_verisi():
    """Her gorevde kartta suresi olculen ciraklar: test puani (ustaya gore normalize, tum tohumlar) ve ARM karar suresi."""
    S = arm_sureleri_tum()
    G = {
        "cartpole": ("expert_cartpole_s0", 630.7, [
            ("kapi", "kapı 2x32", "pilot_cartpole_G-2x32_k16_tau3", "G-2x32_k16_tau3_s0"),
            ("kapi", "kapı 2x64", "pilot_cartpole_G-2x64_k16_tau3", "G-2x64_k16_tau3_s0"),
            ("kapi", "kapı 2x128", "pilot_cartpole_G-2x128_k16_tau2", "G-2x128_k16_tau2_s0"),
            ("kapi", "kapı 2x512", "pilot_cartpole_G-2x512_k16_tau8", "G-2x512_k16_tau8_s0"),
            ("kapi", "kapı 2x1024", "pilot_cartpole_G-2x1024_k16_tau23", "G-2x1024_k16_tau23_s0"),
            ("lin", "doğrusal 4 bit", "klasik_cartpole_K-lin_b4", "K-lin_b4_s0"),
            ("lin", "doğrusal 8 bit", "klasik_cartpole_K-lin_b8", "K-lin_b8_s0"),
            ("lin", "doğrusal float", "klasik_cartpole_K-lin_b0", "K-lin_b0_s0"),
            ("mlp", "MLP 16, 8 bit", "klasik_cartpole_K-16_b8", "K-16_b8_s0"),
            ("mlp", "MLP 16x16, 8 bit", "klasik_cartpole_K-16x16_b8", "K-16x16_b8_s0")]),
        "acrobot": ("expert_acrobot_s0", 840.7, [
            ("kapi", "kapı 2x48", "pilot_acrobot_G-2x48_k16_tau3", "G-2x48_k16_tau3_s0"),
            ("kapi", "kapı 2x64", "pilot_acrobot_G-2x64_k16_tau2", "G-2x64_k16_tau2_s0"),
            ("kapi", "kapı 2x128", "pilot_acrobot_G-2x128_k16_tau2", "G-2x128_k16_tau2_s0"),
            ("kapi", "kapı 2x512", "pilot_acrobot_G-2x512_k16_tau6", "G-2x512_k16_tau6_s0"),
            ("kapi", "kapı 2x1024", "pilot_acrobot_G-2x1024_k16_tau18", "G-2x1024_k16_tau18_s0"),
            ("lin", "doğrusal 4 bit", "klasik_acrobot_K-lin_b4", "K-lin_b4_s0"),
            ("lin", "doğrusal 8 bit", "klasik_acrobot_K-lin_b8", "K-lin_b8_s0"),
            ("lin", "doğrusal float", "klasik_acrobot_K-lin_b0", "K-lin_b0_s0"),
            ("mlp", "MLP 16, 8 bit", "klasik_acrobot_K-16_b8", "K-16_b8_s0"),
            ("mlp", "MLP 16x16, 8 bit", "klasik_acrobot_K-16x16_b8", "K-16x16_b8_s0")]),
        "lunarlander": ("expert_lunarlander_s0", 1050.6, [
            ("kapi", "kapı 2x128", "pilot_lunarlander_G-2x128_k16_tau4", "G-2x128_k16_tau4_s0"),
            ("kapi", "kapı 3x128", "pilot_lunarlander_G-3x128_k16_tau4", "G-3x128_k16_tau4_s0"),
            ("kapi", "kapı 2x256", "pilot_lunarlander_G-2x256_k16_tau8", "G-2x256_k16_tau8_s0"),
            ("kapi", "kapı 2x512", "pilot_lunarlander_G-2x512_k16_tau8", "G-2x512_k16_tau8_s0"),
            ("kapi", "kapı 2x1024", "pilot_lunarlander_G-2x1024_k16_tau16", "G-2x1024_k16_tau16_s0"),
            ("lin", "doğrusal 4 bit", "klasik_lunarlander_K-lin_b4", "K-lin_b4_s0"),
            ("lin", "doğrusal 8 bit", "klasik_lunarlander_K-lin_b8", "K-lin_b8_s0"),
            ("lin", "doğrusal float", "klasik_lunarlander_K-lin_b0", "K-lin_b0_s0"),
            ("mlp", "MLP 32, 8 bit", "klasik_lunarlander_K-32_b8", "K-32_b8_s0"),
            ("mlp", "MLP 64x64, 8 bit", "klasik_lunarlander_K-64x64_b8", "K-64x64_b8_s0"),
            ("mlp", "MLP 64x64 float", "klasik_lunarlander_K-64x64_b0", "K-64x64_b0_s0")]),
        "pendubot": ("expert_pendubot_t6_s0", None, [
            ("lin", "doğrusal 8 bit", "klasik_pendubot_t6_K-lin_b8_m", "K-lin_b8_m_s0"),
            ("mlp", "MLP 16, 8 bit", "klasik_pendubot_t6_K-16_b8_m", "K-16_b8_m_s0"),
            ("mlp", "MLP 32, 8 bit", "klasik_pendubot_t6_K-32_b8_m", "K-32_b8_m_s0"),
            ("mlp", "MLP 64, 8 bit", "klasik_pendubot_t6_K-64_b8_m", "K-64_b8_m_s0"),
            ("mlp", "MLP 32x32, 8 bit", "klasik_pendubot_t6_K-32x32_b8_m", "K-32x32_b8_m_s0"),
            ("mlp", "MLP 64x64, 8 bit", "klasik_pendubot_t6_K-64x64_b8_m", "K-64x64_b8_m_s0"),
            ("mlp", "MLP 64 float", "klasik_pendubot_t6_K-64_b0", "K-64_b0_s0"),
            ("mlp", "MLP 32x32 float", "klasik_pendubot_t6_K-32x32_b0", "K-32x32_b0_s0")]),
    }
    C = {}
    for g, (usta, taban, L) in G.items():
        e = json.load(open("results/%s.json" % usta))
        og = []
        for aile, ad, onek, net in L:
            p = tohumlar(onek)
            ns, kapi, yol = S[(g, net)]
            og.append(dict(aile=aile, ad=ad, puan=p, arm=ns, yol=yol, kapi=kapi,
                           R0=round(json.load(open("results/%s_s0.json" % onek))["test_R"], 2)))
        C[g] = dict(usta=round(e["R_usta"], 2), rastgele=round(e["R_rastgele"], 2), fpga_taban=taban, ogrenci=og)
    # FPGA'da kosan cirak (Pendubot 64, nominal t6 ag, docs/pbk_sonuc.md)
    C["pendubot"]["fpga"] = [dict(ad="MLP 64, 8 bit", ns=1440.8)]
    import glob
    C["pendubot"]["kapi_en_iyi"] = max(json.load(open(f))["test_norm"] for f in glob.glob("results/pilot_pendubot_t6_G-*_s[0-9].json"))
    # kartta kapali dongu, 100 test bolumu (docs/hil_sonuc.md, docs/pb_arm_sonuc.md)
    C["cartpole"]["kart"] = [
        dict(ad="kapı 2x32", yol="ARM", py=500.00, kart=500.00, not_="100 bölümün hepsi 500"),
        dict(ad="doğrusal 4 bit", yol="ARM", py=500.00, kart=500.00, not_="100 bölümün hepsi 500"),
        dict(ad="doğrusal float", yol="ARM", py=500.00, kart=500.00, not_="100 bölümün hepsi 500"),
        dict(ad="kapı 2x128 (τ 8)", yol="FPGA", py=476.82, kart=476.82, not_="her bölümün ödülü Python'la aynı; 47.682 adımda FPGA = ARM")]
    C["pendubot"]["kart"] = [
        dict(ad="MLP 64, 8 bit", yol="ARM", py=843.16, kart=842.73, bpy=99, bkart=99),
        dict(ad="MLP 64, 8 bit", yol="FPGA", py=843.16, kart=842.73, bpy=99, bkart=99, not_="her adımda FPGA kararı = ARM kararı (docs/pbk_sonuc.md)"),
        dict(ad="MLP 32x32, 8 bit", yol="ARM", py=846.32, kart=850.39, bpy=97, bkart=99),
        dict(ad="MLP 64 float", yol="ARM", py=871.76, kart=871.82, bpy=100, bkart=100),
        dict(ad="doğrusal 8 bit", yol="ARM", py=355.18, kart=353.67, bpy=0, bkart=0)]
    return C


def main():
    rng = np.random.default_rng(20261130)
    AG, DEN = {}, {}
    for ad, yol in KAPI.items():
        AG[ad] = kapi_ag(yol)
        n = ref.load_net(yol)
        T = n["_T"]
        lo, hi = T.min(1) - 0.5 * (T.max(1) - T.min(1)) - 0.01, T.max(1) + 0.5 * (T.max(1) - T.min(1)) + 0.01
        X = rng.uniform(lo, hi, (2000, len(lo))).astype(np.float32)
        DEN[ad] = dict(X=X.astype(float).tolist(), a=ref.act(n, X).tolist())
    for ad, yol in KLASIK.items():
        AG[ad], d = klasik_ag(yol)
        mu, sd = np.float32(d["input"]["mu"]), np.float32(d["input"]["std"])
        X = (mu + sd * rng.uniform(-5, 5, (2000, len(mu)))).astype(np.float32)
        if ad.startswith("pb"):
            q = rng.uniform(-np.pi, np.pi, (2000, 2))
            v = rng.uniform(-12, 12, (2000, 2))
            X = np.stack([np.cos(q[:, 0]), np.sin(q[:, 0]), np.cos(q[:, 1]), np.sin(q[:, 1]), v[:, 0], v[:, 1]], 1).astype(np.float32)
        P = gkc.plan(d)
        a = np.argmax(gkc.forward_int(P, gkc.quant_input(d, X)), 1)
        DEN[ad] = dict(X=X.astype(float).tolist(), a=a.tolist())
    # kart sureleri (ns); kaynaklar: results/m2_termo_2026-11-20.csv, m3_lunar, docs/h3_arm_sonuc.md, docs/neon_sonuc.md,
    # docs/pbk_sonuc.md, docs/pbk2_sonuc.md, results/pbdemo_2026-11-30.txt
    SURE = {
        "cp_kapi": dict(arm=457.0, fpga=900.2, termo=283.0, arm_ag=187.5, fpga_ag=630.7, W=2, kapi=63),
        "cp_lin": dict(arm=331.2, arm_float=124.3),
        "ac_kapi": dict(arm=594.9, fpga=1224.0, termo=407.6, arm_ag=196.2, fpga_ag=840.7, W=3, kapi=92),
        "ac_lin": dict(arm=646.8, arm_float=457.8, neon_float=456.3),
        "ll_kapi": dict(arm=2050.3, fpga=1562.2, termo=471.0, arm_ag=1512.2, fpga_ag=1050.6, W=4, kapi=503),
        "ll_lin": dict(arm=894.2, arm_float=651.8, neon_float=533.3),
        "pb_64": dict(neon=2108.0, fpga=1440.8, skaler=10783.0, paket=567.4, fpga_ag=873.4),
        "pb_6432": dict(neon=3944.4, fpga=2281.1, skaler=22565.0),
    }
    # kesisim: ARM ag suresi (termometre haric) - kullanilan kapi; FPGA ag suresi (AXI gidis-donus dahil) W'ye gore
    kes = []
    for r in csv.DictReader(open("results/sweep_2026-11-20.csv")):
        kes.append(dict(gorev=r["task"], W=int(r["W"]), kapi=int(r["gates_used"]), ns=float(r["policy_ns"]),
                        egitilmis=not r["net_id"].startswith("R")))
    m3 = open("results/m3_lunar_2026-11-20.csv").read().split("# -O3")[0]
    for l in m3.splitlines():
        p = l.split(",")
        if p[0] == "ip" and p[1] == "lunarlander":
            kes.append(dict(gorev="lunarlander", W=4, kapi=int(p[3]), ns=float(p[6]), egitilmis=True))
        elif p[0] == "arm" and p[1] == "lunarlander":
            kes.append(dict(gorev="lunarlander", W=4, kapi=int(p[3]), ns=float(p[4]), egitilmis=True))
    FPGA_AG = {2: 630.7, 3: 840.7, 4: 1050.6}
    # pendubot: karar suresi (kart) - dayaniklilik (8 olcum, bulut, 100 Hz)
    A = gd.arm_sureleri()
    A.update(gd.arm_sureleri_f16())  # float 16: nominal egitim, 2026-12-02 kart olcumu
    R = gd.dayaniklilik()
    R.update(gd.dayaniklilik(("results/pendubot_gurultu_f16_ozet.txt",), yalniz={"16_b0"}))
    gur = []
    for ad, e in sorted(R.items()):
        if ("K-" + ad) and (ad, "neon") in A:
            gur.append(dict(ag=ad, mac=A[(ad, "neon")][1], neon=A[(ad, "neon")][0], skaler=A.get((ad, "skaler"), (None,))[0],
                            puan=e.get("ort"), tmin=min(e["tohum"]) if e["tohum"] else None,
                            tmax=max(e["tohum"]) if e["tohum"] else None))
    cirak = cirak_verisi()
    P = json.load(open("data/pendubot_param.json"))
    veri = dict(ag=AG, sure=SURE, kesisim=kes, fpga_ag=FPGA_AG, gurbuzluk=gur, cirak=cirak,
                pb_par={k: P[k] for k in ("m1", "m2", "l1", "l2", "r1", "r2", "I1", "I2", "b1", "b2", "cf1", "cf2", "g", "Ir", "gr")})
    json.dump(veri, open("demo/proje/veri.json", "w"), separators=(",", ":"))
    json.dump(DEN, open("demo/proje/denetim.json", "w"), separators=(",", ":"))
    print("veri.json", os.path.getsize("demo/proje/veri.json"), "denetim.json", os.path.getsize("demo/proje/denetim.json"))
    print("gurbuzluk", gur)
    print("arm anahtarlari", sorted(A)[:20])


if __name__ == "__main__":
    main()
