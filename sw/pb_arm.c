/* Pendubot (6 Nm) kartta, yalnizca ARM: platform arty_ps (bitstream gerekmez, PL'ye dokunulmaz). -O2, -ffast-math YOK.
 * Kutuphane: UserConfig > Libraries'e "m" eklenmeli (sin/cos/atan).
 * Veri ve ag kodu: gen/gen_pb_kart.py (pb_data.h, klasik_table.h + kN_*, neon_table.h + kN_neon.*).
 * 1. Dogruluk (gecmezse sure olculmez): 8 agin 200 altin gozleminde skaler ve NEON eylemi = numpy eylemi; 10.000
 *    rastgele gozlemde NEON = skaler.
 * 2. Fizik (bilgi): 500 (durum, tork) icin RK4 adimi Python (glibc) sonucuyla bit bit; kartta newlib sin/cos/atan
 *    son bitte farkli olabilir, kac adimin birebir oldugu ve en buyuk goreli fark yazilir.
 * 3. Kapali dongu (fizik ve karar ARM'da): test tohumlari 20000-20099, 1000 adim (10 s), dort politika (64 b8 skaler
 *    ve NEON, 64 float, 32x32 b8, dogrusal b8). Bolum odulu, basari ve son durum Python ile karsilastirilir; ana agda
 *    eylem dizisinin Python'dan ilk ayrildigi adim.
 * 4. Sure (100'luk grup medyani / 100): karar (gozlem -> eylem) skaler ve NEON, RK4 adimi, gozlem + odul, ve kapali
 *    dongude adim basina toplam (bolum suresi / 1000, 100 bolumun medyani).
 * Bilgisayarda: -DPB_HOST (sure yok) ve -DPB_NO_NEON (x86'da NEON yok); gen/check_pb_arm.py. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "klasik_table.h"
#ifndef PB_NO_NEON
#include "neon_table.h"
#endif
#include "pb_fizik.h"
#include "pb_data.h"

#ifndef PB_HOST
#include "xparameters.h"
#ifndef XPAR_CPU_CORE_CLOCK_FREQ_HZ
#define XPAR_CPU_CORE_CLOCK_FREQ_HZ XPAR_CPU_CORTEXA9_CORE_CLOCK_FREQ_HZ
#endif
#define GT_LO   (*(volatile uint32_t *)0xF8F00200u)
#define GT_HI   (*(volatile uint32_t *)0xF8F00204u)
#define GT_CTRL (*(volatile uint32_t *)0xF8F00208u)
static inline uint64_t gt_read(void)
{
    uint32_t hi, lo, hi2;
    do { hi = GT_HI; lo = GT_LO; hi2 = GT_HI; } while (hi != hi2);
    return ((uint64_t)hi << 32) | lo;
}
#else
static inline uint64_t gt_read(void) { return 0; }
#endif

#define N_IN    1024
#define N_BATCH 100
#define BATCH   100
#define N_RAND  10000

static double ns_per_tick = 1.0;
static uint32_t bt[N_BATCH > PB_N_EP ? N_BATCH : PB_N_EP];
static float xin[N_IN][8];
static volatile int sink;
static volatile double dsink;
static uint32_t rng = 0x2545F491u;
static inline uint32_t xorshift32(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static int cmp_u32(const void *a, const void *b)
{
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    return (x > y) - (x < y);
}
static double med(int n, double div)
{
    qsort(bt, n, sizeof bt[0], cmp_u32);
    return bt[n / 2] * ns_per_tick / div;
}
#define BATCHED(EXPR, OUT)                                                       \
    do {                                                                         \
        for (int j = 0; j < 2000; j++) { int i = j & (N_IN - 1); EXPR; }         \
        for (int b = 0; b < N_BATCH; b++) {                                      \
            uint64_t t0 = gt_read();                                             \
            for (int q = 0; q < BATCH; q++) { int i = (b * BATCH + q) & (N_IN - 1); EXPR; } \
            bt[b] = (uint32_t)(gt_read() - t0);                                  \
        }                                                                        \
        OUT = med(N_BATCH, BATCH);                                               \
    } while (0)

static void fill_rand(const float *lo, const float *hi, int D)
{
    for (int j = 0; j < N_IN; j++) {
        for (int d = 0; d < D; d++) {
            float sp = hi[d] - lo[d];
            xin[j][d] = lo[d] - 0.1f * sp + 1.2f * sp * ((float)(xorshift32() >> 8) / 16777216.0f);
        }
        for (int d = D; d < 8; d++) xin[j][d] = 0.0f;
    }
}

static int same_d(double a, double b) { return memcmp(&a, &b, sizeof a) == 0; }

/* bir bolum: R, basari, son durum; eylem != NULL ise eylem dizisi */
static void bolum(int (*pol)(const float *), int ep, double *R, int *bas, double son[4], uint8_t *eylem)
{
    double s[4];
    float x[6];
    double r = 0.0;
    int ok = 1;
    const double esik = 0.9 * (pb_par[P_L1] + pb_par[P_L2]);
    memcpy(s, pb_x0[ep], sizeof s);
    for (int t = 0; t < PB_T; t++) {
        pb_gozlem(s, x);
        int a = pol(x);
        if (eylem) eylem[t] = (uint8_t)a;
        pb_adim(pb_par, s, PB_TMAX * (double)(a - 4) / 4.0, PB_DT);
        r += pb_odul(s, PB_HC);
        if (t >= PB_T - 200 && !(pb_yukseklik(pb_par, s) >= esik)) ok = 0;
    }
    *R = r; *bas = ok;
    memcpy(son, s, sizeof s);
}

static uint8_t eyl[PB_T];

/* bir politika icin 100 bolum; ozet satiri; ana agda bolum satirlari; dongu suresi (ns / adim) dondurur */
static double hil(const pb_pol_t *P, const char *yol, int (*pol)(const float *), int ana, int *hata)
{
    int ayni_R = 0, ayni_son = 0, bas_k = 0, bas_p = 0, bas_ayni = 0, ayni_eylem = 0, ilk_min = PB_T;
    double sR = 0, sRp = 0, dmax = 0;
    for (int ep = 0; ep < PB_N_EP; ep++) {
        double R, son[4];
        int b;
        uint64_t t0 = gt_read();
        bolum(pol, ep, &R, &b, son, ana ? eyl : NULL);
        bt[ep] = (uint32_t)(gt_read() - t0);
        sR += R; sRp += P->R[ep];
        ayni_R += same_d(R, P->R[ep]);
        ayni_son += same_d(son[0], P->son[ep][0]) && same_d(son[1], P->son[ep][1]) && same_d(son[2], P->son[ep][2]) &&
                    same_d(son[3], P->son[ep][3]);
        bas_k += b; bas_p += P->bas[ep]; bas_ayni += b == P->bas[ep];
        if (fabs(R - P->R[ep]) > dmax) dmax = fabs(R - P->R[ep]);
        if (ana) {
            int ilk = PB_T;
            for (int t = 0; t < PB_T; t++) if (eyl[t] != pb_eylem0[ep][t]) { ilk = t; break; }
            ayni_eylem += ilk == PB_T;
            if (ilk < ilk_min) ilk_min = ilk;
            printf("BOLUM,%s,%s,%d,%.6f,%.6f,%d,%d,%d\r\n", P->ad, yol, pb_seed0 + ep, R, P->R[ep], b, P->bas[ep], ilk);
        }
    }
    double ns = med(PB_N_EP, PB_T);
    printf("HIL,%s,%s,%.4f,%.4f,%d,%d,%d,%d,%d,%.3e", P->ad, yol, sR / PB_N_EP, sRp / PB_N_EP, ayni_R, ayni_son, bas_k,
           bas_p, bas_ayni, dmax);
    if (ana) printf(",%d,%d", ayni_eylem, ilk_min);
    printf("\r\n");
    if (bas_ayni < 90) (*hata)++;   /* 100 bolumun en az 90'inda basari ayni olmali; yoksa bir sey bozuk */
    return ns;
}

int main(void)
{
    printf("\r\npb_arm (Pendubot 6 Nm kartta: ARM'da karar ve kapali dongu)\r\n");
#ifndef PB_HOST
    uint32_t ctrl = GT_CTRL;
    if (!(ctrl & 1u)) { GT_CTRL = ctrl | 1u; printf("global timer kapaliydi, acildi\r\n"); }
    ns_per_tick = 1e9 / ((double)XPAR_CPU_CORE_CLOCK_FREQ_HZ / 2.0 / (double)(((GT_CTRL >> 8) & 0xFFu) + 1u));
#endif
#if defined(__OPTIMIZE__)
    printf("derleyici iyilestirmesi acik (__OPTIMIZE__); seviye UserConfig'de\r\n");
#else
    printf("UYARI: -O0 ile derlenmis, sureler gecersiz. UserConfig'de -O2 secin.\r\n");
#endif

    /* 1. dogruluk */
    int bad = 0;
    for (int k = 0; k < KL_N; k++) {
        const kl_net_t *n = &kl_nets[k];
        int e = 0, en = 0, er = 0;
        for (int i = 0; i < KL_GOLD; i++) {
            e += n->policy_from_obs(n->gx[i]) != n->ga[i];
#ifndef PB_NO_NEON
            en += kn_neon[k](n->gx[i]) != n->ga[i];
#endif
        }
#ifndef PB_NO_NEON
        for (int r = 0; r < N_RAND / N_IN + 1; r++) {
            fill_rand(n->lo, n->hi, n->D);
            for (int j = 0; j < N_IN; j++) er += kn_neon[k](xin[j]) != n->policy_from_obs(xin[j]);
        }
#endif
        printf("%s (bit %d, %d MAC): altin %d -> skaler %d, NEON %d hata; rastgele %d: NEON != skaler %d -> %s\r\n",
               n->net_id, n->bits, n->macs, KL_GOLD, e, en, (N_RAND / N_IN + 1) * N_IN, er, (e | en | er) ? "KALDI" : "GECTI");
        bad += e + en + er;
    }
    if (bad) { printf("DOGRULUK KALDI: devam edilmedi. Ciktiyi inceleyin.\r\n"); return 1; }

    /* 2. fizik (bilgi) */
    {
        int ayni = 0;
        double gmax = 0;
        for (int j = 0; j < PB_N_FIZ; j++) {
            double s[4];
            memcpy(s, pb_fiz_s[j], sizeof s);
            pb_adim(pb_par, s, pb_fiz_u[j], PB_DT);
            int a = 1;
            for (int i = 0; i < 4; i++) {
                a &= same_d(s[i], pb_fiz_y[j][i]);
                double g = fabs(s[i] - pb_fiz_y[j][i]) / (fabs(pb_fiz_y[j][i]) + 1e-300);
                if (g > gmax) gmax = g;
            }
            ayni += a;
        }
        printf("FIZIK: %d RK4 adimindan %d birebir Python ile ayni, en buyuk goreli fark %.3e\r\n", PB_N_FIZ, ayni, gmax);
    }

    /* 3. kapali dongu */
    printf("HIL_BASLA\r\nHIL,pol,yol,ort_R_kart,ort_R_python,R_birebir,son_durum_birebir,basari_kart,basari_python,"
           "basari_ayni,en_buyuk_R_farki[,eylem_dizisi_birebir,ilk_fark_adim_min]\r\n");
    printf("BOLUM,pol,yol,tohum,R_kart,R_python,basari_kart,basari_python,ilk_fark_adim\r\n");
    int hata = 0;
    double ns_hil[PB_N_POL + 1];
    for (int k = 0; k < PB_N_POL; k++) {
        const pb_pol_t *P = &pb_pol[k];
        ns_hil[k] = hil(P, "skaler", kl_nets[P->kl].policy_from_obs, k == 0, &hata);
    }
#ifndef PB_NO_NEON
    ns_hil[PB_N_POL] = hil(&pb_pol[0], "neon", kn_neon[pb_pol[0].kl], 1, &hata);
#endif
    printf("HIL_BITTI\r\n");
    (void)ns_hil;
    if (hata) printf("UYARI: %d politikada basari 100 bolumun 90'indan azinda Python ile ayni\r\n", hata);

#ifndef PB_HOST
    /* 4. sure */
    printf("CSV_BASLA\r\ntur,ad,bit,MAC,yol,ns\r\n");
    for (int k = 0; k < KL_N; k++) {
        const kl_net_t *n = &kl_nets[k];
        fill_rand(n->lo, n->hi, n->D);
        double t;
        BATCHED(sink = n->policy_from_obs(xin[i]), t);
        printf("karar,%s,%d,%d,skaler,%.1f\r\n", n->net_id, n->bits, n->macs, t);
        BATCHED(sink = kn_neon[k](xin[i]), t);
        printf("karar,%s,%d,%d,neon,%.1f\r\n", n->net_id, n->bits, n->macs, t);
    }
    {
        static double S[N_IN][4];
        for (int j = 0; j < N_IN; j++) memcpy(S[j], pb_fiz_s[j % PB_N_FIZ], sizeof S[j]);
        double t;
        BATCHED({ double s[4]; memcpy(s, S[i], sizeof s); pb_adim(pb_par, s, pb_fiz_u[i % PB_N_FIZ], PB_DT); dsink = s[3]; }, t);
        printf("fizik,rk4_adim,0,0,skaler,%.1f\r\n", t);
        BATCHED({ float x[6]; pb_gozlem(S[i], x); dsink = x[5] + pb_odul(S[i], PB_HC) + pb_yukseklik(pb_par, S[i]); }, t);
        printf("fizik,gozlem_odul_yukseklik,0,0,skaler,%.1f\r\n", t);
    }
    for (int k = 0; k < PB_N_POL; k++)
        printf("dongu,%s,%d,0,skaler,%.1f\r\n", pb_pol[k].ad, pb_pol[k].bits, ns_hil[k]);
    printf("dongu,%s,%d,0,neon,%.1f\r\n", pb_pol[0].ad, pb_pol[0].bits, ns_hil[PB_N_POL]);
    printf("CSV_BITTI\r\n");
#endif
    printf("PB_ARM BITTI\r\n");
    return 0;
}
