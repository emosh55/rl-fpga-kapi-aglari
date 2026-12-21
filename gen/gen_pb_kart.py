"""Pendubot (6 Nm) kart paketi, 1. kisim (yalnizca ARM, bitstream yok): sw/pb_arm.c icin veri ve ag kodu.
1. Ag kodu: gen_klasik_c (skaler; nicemli aglar tamsayi, float aglar float32) ve gen_klasik_neon (NEON) ayni 8 ag icin
   -> gen/out/pb/ (k0..k7). Her agin 200 altin gozlemi gen_klasik_c'deki kuralla (esik araligi +- %10).
2. Fizik: sw/pb_fizik.h'deki adim train/pendubot.py step_state ile AYNI islem sirasi (RK4, dt 0.01, 1 adim / karar).
   Python (glibc) ile bilgisayarda (glibc) birebir olmali; kartta newlib sin/cos/atan son bitte farkli olabilir.
   500 durum + tork icin beklenen sonraki durum (yorungeden) pb_data.h'ye yazilir (kartta bilgi amacli karsilastirma).
3. Kapali dongu (HIL, fizik ARM'da): test tohumlari 20000-20099 (train/klasik.py ile ayni), 1000 adim. Her politika
   icin bolum odulu, basari (son 2 s uc yukseklik >= 0.9 (l1 + l2)) ve son durum; ana ag (64 b8) icin eylem dizileri de
   (kartta yorunge ilk nerede ayrilirsa bulunur). Ortalama odul egitimdeki test_R ile ayni olmali (ag JSON'u).
Kullanim: python gen/gen_pb_kart.py  ->  gen/out/pb/ ve paketler/sw/pb_arm.zip (--zip ile)
Gurbuz aglar (ayni sw/pb_arm.c, baska veri): python gen/gen_pb_kart.py --on pendubot_t6r --out gen/out/pbg
  --aglar 64x32_b8_m 64_b8_m 96_b8_m 128_b8_m 32x32_b8_m 48x48_b8_m 64x64_b8_m 64_b0 --hil 64x32_b8_m 64_b8_m 128_b8_m 64_b0
  Kapali dongu yine bozulmasiz ortamda (train/pendubot.py); gurbuz aglarin egitimdeki test_R'si bozulmali ortamda
  olculdugu icin onunla karsilastirma yapilmaz, kartin beklenen sonucu Python yeniden oynatmasi."""
import argparse, json, math, os, shutil, sys, zipfile
import numpy as np
KOK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
sys.path.insert(0, os.path.join(KOK, "gen"))
sys.path.insert(0, os.path.join(KOK, "train"))
import gen_klasik_c as gk
import gen_klasik_neon as gn
import pendubot as pb

OUT = "gen/out/pb"
AGLAR = [f"pendubot_t6_K-{h}_s0" for h in
         ["lin_b8_m", "16_b8_m", "32_b8_m", "64_b8_m", "32x32_b8_m", "64x64_b8_m", "64_b0", "32x32_b0"]]
HIL = ["64_b8_m", "64_b0", "32x32_b8_m", "lin_b8_m"]      # kapali dongu politikalari (ilki ana ag)
TEST = list(range(20000, 20100))
TMAX = 6.0
N_FIZ = 500
PAR = ["m1", "m2", "l1", "l2", "r1", "r2", "I1", "I2", "b1", "b2", "cf1", "cf2", "g", "Ir", "gr"]


def hx(v):
    return float(v).hex()


def politika(d):
    """Gozlem dizisi (n, 6) float32 -> eylem (n,); C koduyla ayni (nicemli: tamsayi, float: sirali float32)."""
    if d["bits"]:
        P = gk.plan(d)
        return lambda X: np.argmax(gk.forward_int(P, gk.quant_input(d, X)), 1)
    return lambda X: np.argmax(gk.forward_float(d, gk.quant_input(d, X), seq=True), 1)


def oyna(pol, x0s):
    """Butun bolumler birlikte; fizik her bolum icin train/pendubot.py step_state (Python float, glibc)."""
    S = [tuple(s) for s in x0s]
    n = len(S)
    R, H = np.zeros(n), np.zeros((n, pb.T_MAX))
    A = np.zeros((n, pb.T_MAX), np.uint8)
    Y = np.zeros((n, pb.T_MAX + 1, 4))
    Y[:, 0] = S
    for t in range(pb.T_MAX):
        a = pol(np.stack([pb.obs_of(s) for s in S]))
        for i in range(n):
            u = TMAX * (int(a[i]) - 4) / 4.0
            S[i] = pb.step_state(S[i], u)
            R[i] += pb.odul(S[i])
            H[i, t] = pb.yukseklik(S[i])
            A[i, t] = a[i]
            Y[i, t + 1] = S[i]
    bas = (H[:, -200:] >= 0.9 * (pb.P["l1"] + pb.P["l2"])).all(1)
    return R, bas, S, A, Y


def main():
    global AGLAR, HIL, OUT
    ap = argparse.ArgumentParser()
    ap.add_argument("--zip", default=None)
    ap.add_argument("--on", default="pendubot_t6", help="ag on eki (pendubot_t6 = bozulmasiz, pendubot_t6r = gurbuz)")
    ap.add_argument("--aglar", nargs="+", default=None, help="ag sonekleri, ornek 64x32_b8_m (varsayilan: AGLAR)")
    ap.add_argument("--hil", nargs="+", default=None, help="kapali dongu aglari, ilki ana ag (varsayilan: HIL)")
    ap.add_argument("--out", default=OUT)
    a = ap.parse_args()
    if a.aglar:
        AGLAR = [f"{a.on}_K-{h}_s0" for h in a.aglar]
    if a.hil:
        HIL = a.hil
    OUT = a.out
    assert all(f"{a.on}_K-{h}_s0" in AGLAR for h in HIL), "kapali dongu aglari ag listesinde olmali"
    assert pb.P["kaynak"].startswith("double_pendulum"), "data/pendubot_param.json yok"
    gk.main(AGLAR, f"{OUT}/klasik")
    gn.main(AGLAR, f"{OUT}/neon", esik=False)
    x0s = []
    for s in TEST:
        e = pb.Pendubot(tmax=TMAX)
        e.reset(seed=s)
        x0s.append(e.state)
    h = ["/* Otomatik uretildi: gen/gen_pb_kart.py. Pendubot 6 Nm kapali dongu verisi (double'lar onaltilik: birebir). */",
         "#ifndef PB_DATA_H", "#define PB_DATA_H", "#include <stdint.h>",
         f"#define PB_N_EP {len(TEST)}", f"#define PB_T {pb.T_MAX}", f"#define PB_N_FIZ {N_FIZ}", f"#define PB_N_POL {len(HIL)}",
         f"#define PB_TMAX {hx(TMAX)}", f"#define PB_DT {hx(pb.DT)}", f"#define PB_HC {hx(pb.HIZ_CEZA)}",
         "static const double pb_par[" + str(len(PAR)) + "] = {" + ", ".join(hx(pb.P[k]) for k in PAR) + "};   /* " +
         " ".join(PAR) + " */",
         f"static const int pb_seed0 = {TEST[0]};",
         "static const double pb_x0[PB_N_EP][4] = {" + ", ".join("{" + ", ".join(hx(v) for v in s) + "}" for s in x0s) + "};"]
    sat = []
    for k, hn in enumerate(HIL):
        n = f"{a.on}_K-{hn}_s0"
        d = json.load(open(f"data/klasik/{n}.json"))
        R, bas, S, A, Y = oyna(politika(d), x0s)
        if a.on == "pendubot_t6":
            tR = json.load(open(f"results/klasik_pendubot_t6_K-{hn}_s0.json"))["test_R"]
            print(f"{hn}: R ort {R.mean():.4f} (egitim test_R {tR:.4f}, fark {R.mean() - tR:+.2e}), basari "
                  f"{int(bas.sum())}/100", flush=True)
            assert abs(R.mean() - tR) < 1e-6 * max(1, abs(tR)), f"{hn}: Python yeniden oynatma egitimdeki test_R'yi vermedi"
        else:   # gurbuz ag: test_R bozulmali ortamda olculdu, karsilastirilamaz
            print(f"{a.on} {hn}: bozulmasiz ortamda R ort {R.mean():.4f}, basari {int(bas.sum())}/100", flush=True)
        h += [f"static const double pb_R{k}[PB_N_EP] = {{{', '.join(hx(v) for v in R)}}};",
              f"static const uint8_t pb_bas{k}[PB_N_EP] = {{{', '.join(str(int(v)) for v in bas)}}};",
              f"static const double pb_son{k}[PB_N_EP][4] = {{" + ", ".join("{" + ", ".join(hx(v) for v in s) + "}" for s in S) + "};"]
        if k == 0:
            h.append("static const uint8_t pb_eylem0[PB_N_EP][PB_T] = {" +
                     ",\n".join("{" + ",".join(map(str, r)) + "}" for r in A) + "};")
            # fizik denetimi icin durumlar: ana agin yorungelerinden 500 (durum, tork)
            rng = np.random.default_rng(3)
            fs = []
            for j in range(N_FIZ):
                i, t = int(rng.integers(len(TEST))), int(rng.integers(pb.T_MAX))
                s = tuple(float(v) for v in Y[i, t])
                u = TMAX * (int(A[i, t]) - 4) / 4.0
                y = pb.step_state(s, u)
                assert y == tuple(Y[i, t + 1])
                fs.append((s, u, y))
            h += ["static const double pb_fiz_s[PB_N_FIZ][4] = {" + ", ".join("{" + ", ".join(hx(v) for v in s) + "}" for s, _, _ in fs) + "};",
                  "static const double pb_fiz_u[PB_N_FIZ] = {" + ", ".join(hx(u) for _, u, _ in fs) + "};",
                  "static const double pb_fiz_y[PB_N_FIZ][4] = {" + ", ".join("{" + ", ".join(hx(v) for v in y) + "}" for _, _, y in fs) + "};"]
        sat.append(f'    {{"{hn}", {AGLAR.index(n)}, {d["bits"]}, pb_R{k}, pb_bas{k}, pb_son{k}}},')
    h += ["typedef struct { const char *ad; int kl; int bits; const double *R; const uint8_t *bas; const double (*son)[4]; } pb_pol_t;",
          "static const pb_pol_t pb_pol[PB_N_POL] = {", *sat, "};", "#endif"]
    open(f"{OUT}/pb_data.h", "w").write("\n".join(h) + "\n")
    print(f"{OUT}/pb_data.h: {os.path.getsize(f'{OUT}/pb_data.h') / 1e6:.2f} MB")
    if a.zip:
        dosya = [f"{OUT}/pb_data.h", "sw/pb_arm.c", "sw/pb_fizik.h"]
        dosya += [f"{OUT}/klasik/{f}" for f in sorted(os.listdir(f"{OUT}/klasik"))]
        dosya += [f"{OUT}/neon/{f}" for f in sorted(os.listdir(f"{OUT}/neon"))]
        with zipfile.ZipFile(a.zip, "w", zipfile.ZIP_DEFLATED) as z:
            for f in dosya:
                z.write(f, os.path.basename(f))
        print(f"{a.zip}: {len(dosya)} dosya (duz)")


if __name__ == "__main__":
    main()
