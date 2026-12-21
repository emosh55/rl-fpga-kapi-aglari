"""Swing-up 8 bit MLP 16 (5 -> 16 -> 2, 112 MAC) FPGA'da ve ARM'da: dis degerlendirmenin 3. onceligi (2026-12-02).
Raporda swing-up'in ARM ve FPGA sureleri yalnizca modelden geliyordu; bu paket ikisini de kartta olcer.
FPGA tarafi Pendubot'taki elle yazilmis DSP cekirdeginin ayni ureteci (gen/gen_mlp_v.py, --g1 1 --p2 8: 16 + 16 = 32 DSP)
ve ayni AXI-Lite kabugu (gen/gen_pbk.py: wrapper, testbench, tablo; D=5, W=2, 2 eylem). Vivado betikleri ayni
(hw/pbk.tcl, guvenlik_kontrol.tcl, pbkb_bitstream.tcl; etiket su_16_v, proje C:/fpga/suk).
ARM tarafinda FPGA'daki ag (k0) ve swing-up'ta olcutu gecen en kucuk float aglar (k1 float 8, 56 MAC; k2 float 16,
112 MAC) skaler C ve NEON ile surelenir: Pendubot'taki float 16 eksiginin swing-up'taki karsiligi.
Kapali dongu (fizik ARM'da, train/swingup.py step_state ile ayni islem sirasi): 100 test bolumu (20000-20099), 500 adim;
FPGA eylemi her adimda ARM skalerle karsilastirilir.
Kullanim: python gen/gen_suk.py [--dogrula 20000] [--zip]  -> hw/ip/suv/, hw/ip/suk/, hw/tb/, gen/out/suk/
  --zip: paketler/hw/suk_vivado.zip (C:/fpga'ya acilir -> C:/fpga/suv) ve sw/suk_vitis.zip (duz)."""
import argparse, json, math, os, sys, zipfile
import numpy as np
KOK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
sys.path.insert(0, os.path.join(KOK, "gen"))
sys.path.insert(0, os.path.join(KOK, "train"))
import gen_klasik_c as gk
import gen_klasik_neon as gn
import gen_mlp_v as gmv
import gen_pbk as gpk
import swingup as su

NET = "swingup_K-16_b8_s0"
TAG = "su_16_v"
AGLAR = [NET, "swingup_K-8_b0_s0", "swingup_K-16_b0_s0"]   # k0 FPGA'daki ag; k1, k2 yalnizca ARM
OUT = "gen/out/suk"
TEST = list(range(20000, 20100))
G1, P2 = 1, 8
N_RAND, N_YOR = 200, 200
HEDEF = "paketler"


def hx(v):
    return float(v).hex()


def politika(d):
    if d["bits"]:
        P = gk.plan(d)
        return lambda X: np.argmax(gk.forward_int(P, gk.quant_input(d, X)), 1)
    return lambda X: np.argmax(gk.forward_float(d, gk.quant_input(d, X), seq=True), 1)


def oyna(pol, x0s):
    """Butun bolumler birlikte; fizik train/swingup.py step_state (Python float, glibc cos/sin), odul gym ortamiyla ayni."""
    S = [tuple(s) for s in x0s]
    n = len(S)
    R, T = np.zeros(n), np.full(n, su.T_MAX)
    canli = np.ones(n, bool)
    Y = np.zeros((n, su.T_MAX + 1, 4))
    Y[:, 0] = S
    A0 = np.zeros(su.T_MAX, np.uint8)
    for t in range(su.T_MAX):
        idx = np.flatnonzero(canli)
        if len(idx) == 0:
            break
        a = pol(np.stack([su.obs_of(S[i]) for i in idx]))
        for i, ai in zip(idx, a):
            if i == 0:
                A0[t] = ai
            S[i], term = su.step_state(S[i], int(ai))
            Y[i, t + 1] = S[i]
            if term:
                canli[i] = False
                T[i] = t + 1
            else:
                R[i] += (1.0 + math.cos(S[i][2])) / 2.0
    return R, T, S, Y, A0


def golden(it, Y, T):
    d, D = it["d"], it["D"]
    rng = np.random.default_rng(11)
    Tq = np.asarray(json.load(open("data/thresholds_swingup_k16.json"))["thresholds"], np.float32)
    lo, hi = Tq[:, 0], Tq[:, -1]
    X = (lo - 0.1 * (hi - lo) + 1.2 * (hi - lo) * rng.random((N_RAND, D))).astype(np.float32)
    mu, sd = np.float32(d["input"]["mu"]), np.float32(d["input"]["std"])
    X[0], X[1], X[2] = mu + sd * np.float32(10), mu - sd * np.float32(10), mu
    Xy = [su.obs_of(tuple(Y[i, t])) for i in range(20) for t in range(0, min(int(T[i]), su.T_MAX), 25)][:N_YOR]
    X = np.concatenate([X, np.stack(Xy).astype(np.float32)])
    q = gk.quant_input(d, X)
    h = gk.forward_int(it["P"], q)
    raw = h * (1 << (16 - it["F"]))
    assert np.all(np.abs(raw) < 2 ** 31)
    act = np.argmax(h, 1)
    words = np.zeros((len(X), it["W"]), np.uint64)
    for j in range(D):
        words[:, j // 4] |= (q[:, j].astype(np.int64) & 0xFF).astype(np.uint64) << np.uint64(8 * (j % 4))
    return X, words.astype(np.uint32), raw.astype(np.int64), act, lo, hi


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dogrula", type=int, default=0, help="cekirdegi iverilog ile N rastgele girdide dogrula")
    ap.add_argument("--zip", action="store_true")
    a = ap.parse_args()
    for p in ["hw/ip/suv", "hw/ip/suk", "hw/tb", OUT]:
        os.makedirs(p, exist_ok=True)
    # 1. ARM ag kodu (skaler + NEON), k0 = FPGA'daki ag
    gk.main(AGLAR, f"{OUT}/klasik")
    gn.main(AGLAR, f"{OUT}/neon", esik=False)
    # 2. cekirdek
    gmv.NET, gmv.TAG, gmv.MOD = NET, TAG, f"hk_{TAG}"
    d, P = gmv.plan()
    yol = f"hw/ip/suv/hk_{TAG}.v"
    open(yol, "w").write(gmv.core(P, G1, P2))
    print(f"{yol}: g1 {G1}, p2 {P2}, DSP {P[0]['W'].shape[0] // G1 + P[1]['W'].shape[0] * P2}")
    if a.dogrula and not gmv.dogrula(P, a.dogrula, G1, P2, yol):
        sys.exit("cekirdek dogrulamasi KALDI")
    # 3. kapali dongu (Python): FPGA'daki ag ve iki float rakip
    x0s = []
    for s in TEST:
        e = su.CartPoleSwingUp()
        e.reset(seed=s)
        x0s.append(e.state)
    oyun = {}
    for n in AGLAR:
        dn = json.load(open(f"data/klasik/{n}.json"))
        R, T, S, Y, A0 = oyna(politika(dn), x0s)
        tR = json.load(open(f"results/klasik_swingup_{n.split('_', 1)[1]}.json"))["test_R"]
        print(f"{n}: Python R ort {R.mean():.4f} (egitim test_R {tR:.4f}), tasma {int((T < su.T_MAX).sum())}/100")
        oyun[n] = (R, T, S, Y, A0)
    # 4. kabuk, testbench, tablo (gen_pbk'nin genel fonksiyonlari)
    gpk.NET = NET
    D, A = len(d["input"]["mu"]), d["layers"][-1]["n_out"]
    it = dict(d=d, P=P, D=D, A=A, W=(8 * D + 31) // 32, F=P[-1]["F"], out=f"layer{2 * len(d['layers'])}_out", k=0)
    X, words, raw, act, lo, hi = golden(it, oyun[NET][3], oyun[NET][1])
    mod = f"hk_{TAG}"
    open(f"hw/ip/suk/axi_pbk_{TAG}.v", "w").write(gpk.wrapper(it, TAG, mod).replace(
        "(hls4ml, Vitis HLS 2024.1)", "(elle yazilmis, gen/gen_mlp_v.py)"))
    open(f"hw/tb/tb_pbk_{TAG}.v", "w").write(gpk.testbench(it, TAG, words, raw, act))
    open(f"{OUT}/pbk_table.h", "w").write(gpk.tablo(it, TAG, X, words, raw, act, lo, hi))
    print(f"{TAG}: D={D} A={A} W={it['W']} F={it['F']}, {len(act)} altin vektor, eylem dagilimi {np.bincount(act, minlength=A).tolist()}")
    # 5. kapali dongu verisi
    R, T, S, Y, A0 = oyun[NET]
    h = ["/* Otomatik uretildi: gen/gen_suk.py. Swing-up kapali dongu verisi (double'lar onaltilik: birebir). */",
         "#ifndef SU_DATA_H", "#define SU_DATA_H", "#include <stdint.h>",
         f"#define SU_N_EP {len(TEST)}", f"#define SU_T {su.T_MAX}",
         f"static const int su_seed0 = {TEST[0]};",
         "static const double su_x0[SU_N_EP][4] = {" + ", ".join("{" + ", ".join(hx(v) for v in s) + "}" for s in x0s) + "};",
         "static const double su_R[SU_N_EP] = {" + ", ".join(hx(v) for v in R) + "};",
         "static const int su_T[SU_N_EP] = {" + ", ".join(str(int(v)) for v in T) + "};",
         "static const uint8_t su_eylem0[SU_T] = {" + ",".join(map(str, A0)) + "};",
         "#endif"]
    open(f"{OUT}/su_data.h", "w").write("\n".join(h) + "\n")
    if a.zip:
        os.makedirs(f"{HEDEF}/hw", exist_ok=True); os.makedirs(f"{HEDEF}/sw", exist_ok=True)
        z1 = f"{HEDEF}/hw/suk_vivado.zip"
        with zipfile.ZipFile(z1, "w", zipfile.ZIP_DEFLATED) as z:
            for f in [f"hw/ip/suk/axi_pbk_{TAG}.v", f"hw/ip/suv/hk_{TAG}.v", f"hw/tb/tb_pbk_{TAG}.v", "hw/pbk.tcl",
                      "hw/pbkb_bitstream.tcl", "hw/guvenlik_kontrol.tcl"]:
                z.write(f, f"suv/{os.path.basename(f)}")
            z.writestr("suv/pbk_etiket.txt", TAG + "\n")
            z.writestr("suv/pbk_proje.txt", "suk\n")
            n1 = len(z.namelist())
        z2 = f"{HEDEF}/sw/suk_vitis.zip"
        dosya = ["sw/suk_test.c", f"{OUT}/pbk_table.h", f"{OUT}/su_data.h"]
        dosya += sorted(f"{OUT}/klasik/{f}" for f in os.listdir(f"{OUT}/klasik"))
        dosya += sorted(f"{OUT}/neon/{f}" for f in os.listdir(f"{OUT}/neon"))
        assert len(set(map(os.path.basename, dosya))) == len(dosya)
        with zipfile.ZipFile(z2, "w", zipfile.ZIP_DEFLATED) as z:
            for f in dosya:
                z.write(f, os.path.basename(f))
        print(f"{z1}: {n1} dosya (suv/); {z2}: {len(dosya)} dosya (duz)")


if __name__ == "__main__":
    main()
