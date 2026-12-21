/* Swing-up 8 bit MLP 16 (5 -> 16 -> 2, 112 MAC) FPGA'da (elle yazilmis DSP cekirdegi hk_su_16_v + AXI-Lite kabugu,
 * gen/gen_suk.py) ve ARM'da; ayrica swing-up'ta olcutu gecen en kucuk float aglar (float 8, float 16) yalnizca ARM'da.
 * Platform: arty_suk (bitstream'li). -O2, -ffast-math YOK. UserConfig > Libraries'e "m" eklenmeli (cos/sin).
 * Kayit haritasi gen_pbk ile ayni: 0x00/0x04 nicemli giris (int8, kelime k bayt j = q_(4k+j)), 0x04 baslatir; 0x10 bit 31
 * gecerli, 3:0 eylem; 0x14 PL cevrim sayaci; 0x18/0x1C puan 0/1 (ham ap_fixed<32,16>).
 * 1. Dogruluk (gecmezse devam edilmez): 400 altin gozlem: ARM paketleme = Python kelimeleri; FPGA eylemi ve 2 puan =
 *    Python; ARM skaler ve NEON eylemi = Python. Uc ARM aginin kendi 200 altin gozlemi (skaler, NEON) ve 10.240 rastgele
 *    gozlemde NEON = skaler. 10.240 rastgele gozlemde FPGA karari = ARM karari.
 * 2. Kapali dongu (fizik ARM'da, train/swingup.py step_state ile ayni islem sirasi): 100 test bolumu, 500 adim; denetimli
 *    FPGA dongusunde her adimda FPGA eylemi = ARM skaler; FPGA, ARM skaler ve NEON donguleri bolum bolum ayni odul.
 * 3. Sure (100'luk grup medyani / 100): paketleme, FPGA ag (hazir kelimeler), FPGA karar (paketleme dahil), her ARM agi
 *    skaler ve NEON; fizik adimi; kapali dongude adim basina toplam.
 * Bilgisayar denetimi: -DSUK_HOST (FPGA ve sure yok), x86'da ek olarak -DSUK_NO_NEON. Tahmin: docs/suk_tahmin.md. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "pbk_table.h"
#include "klasik_table.h"
#ifndef SUK_NO_NEON
#include "neon_table.h"
#endif
#include "su_data.h"

#ifndef SUK_HOST
#include "xparameters.h"
#ifndef XPAR_CPU_CORE_CLOCK_FREQ_HZ
#define XPAR_CPU_CORE_CLOCK_FREQ_HZ XPAR_CPU_CORTEXA9_CORE_CLOCK_FREQ_HZ
#endif
#define REG(off) (*(volatile uint32_t *)(uintptr_t)(PBK_BASE + (off)))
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
#define VALID   0x80000000u
#define POLL_MAX 1000

#define N_IN    1024
#define N_BATCH 100
#define BATCH   100
#define N_RAND  10000

static double ns_per_tick = 1.0;
static uint32_t bt[N_BATCH > SU_N_EP ? N_BATCH : SU_N_EP];
static float xin[N_IN][8];
static uint32_t win[N_IN][2];
static volatile int sink;
static volatile double dsink;
static unsigned maxpoll;
#ifndef SUK_HOST
static unsigned timeouts;
#endif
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

#ifndef SUK_HOST
/* FPGA: hazir kelimeleri yaz, gecerli olana kadar 0x10'u oku; eylem ya da -1 (zaman asimi) */
static inline int fpga_net(const uint32_t *w)
{
    REG(0x00) = w[0];
    REG(0x04) = w[1];
    uint32_t r;
    unsigned n = 0;
    do { r = REG(0x10); n++; } while (!(r & VALID) && n < POLL_MAX);
    if (n > maxpoll) maxpoll = n;
    if (!(r & VALID)) { timeouts++; return -1; }
    return (int)(r & 0xFu);
}
static inline int fpga_karar(const float *x)
{
    uint32_t w[2];
    pbk_pack(x, w);
    return fpga_net(w);
}
static int fpga_karar_f(const float *x) { return fpga_karar(x); }
static unsigned capraz;
static int fpga_denetimli(const float *x)
{
    int a = fpga_karar(x);
    if (a != PBK_ARM(x)) capraz++;
    return a;
}
#endif
static int arm_karar(const float *x) { return PBK_ARM(x); }
#ifndef SUK_NO_NEON
static int neon_karar(const float *x) { return PBK_NEON(x); }
#endif

static int same_d(double a, double b) { return memcmp(&a, &b, sizeof a) == 0; }

/* train/swingup.py step_state ile ayni islem sirasi (gymnasium CartPole Euler adimi); x tasarsa 1 */
static inline int su_step(double s[4], int a)
{
    const double g = 9.8, mc = 1.0, mp = 0.1, length = 0.5, fmag = 10.0, tau = 0.02;
    const double tm = mp + mc, pml = mp * length;
    double f = a == 1 ? fmag : -fmag;
    double c = cos(s[2]), sn = sin(s[2]);
    double temp = (f + pml * (s[3] * s[3]) * sn) / tm;
    double thacc = (g * sn - c * temp) / (length * (4.0 / 3.0 - mp * (c * c) / tm));
    double xacc = temp - pml * thacc * c / tm;
    double x = s[0] + tau * s[1], xd = s[1] + tau * xacc, th = s[2] + tau * s[3], thd = s[3] + tau * thacc;
    s[0] = x; s[1] = xd; s[2] = th; s[3] = thd;
    return x < -2.4 || x > 2.4;
}
static inline void su_obs(const double s[4], float *o)
{
    o[0] = (float)s[0]; o[1] = (float)s[1]; o[2] = (float)cos(s[2]); o[3] = (float)sin(s[2]); o[4] = (float)s[3];
}

static void bolum(int (*pol)(const float *), int ep, double *R, int *T, uint8_t *eylem)
{
    double s[4];
    float x[8] = {0};
    double r = 0.0;
    int tt = SU_T;
    memcpy(s, su_x0[ep], sizeof s);
    for (int t = 0; t < SU_T; t++) {
        su_obs(s, x);
        int a = pol(x);
        if (a < 0) a = 0;   /* zaman asimi (sayilir, dogruluk KALDI olur) */
        if (eylem) eylem[t] = (uint8_t)a;
        if (su_step(s, a)) { tt = t + 1; break; }
        r += (1.0 + cos(s[2])) / 2.0;
    }
    *R = r; *T = tt;
}

static double Rk[3][SU_N_EP];
static uint8_t eyl[SU_T];

static double hil(const char *yol, int (*pol)(const float *), int sira)
{
    int ayni_R = 0, ayni_T = 0, tasma = 0, ayni_eylem = 0;
    double sR = 0, sp = 0;
    for (int ep = 0; ep < SU_N_EP; ep++) {
        double R;
        int T;
        uint64_t t0 = gt_read();
        bolum(pol, ep, &R, &T, ep == 0 ? eyl : NULL);
        bt[ep] = (uint32_t)((gt_read() - t0) / (uint64_t)T);
        Rk[sira][ep] = R;
        sR += R; sp += su_R[ep];
        ayni_R += same_d(R, su_R[ep]); ayni_T += T == su_T[ep]; tasma += T < SU_T;
        if (ep == 0) {
            int ilk = T;
            for (int t = 0; t < T; t++) if (eyl[t] != su_eylem0[t]) { ilk = t; break; }
            ayni_eylem = ilk;
        }
    }
    double ns = med(SU_N_EP, 1.0);
    printf("HIL,%s,%.4f,%.4f,%d,%d,%d,%d,%.1f\r\n", yol, sR / SU_N_EP, sp / SU_N_EP, ayni_R, ayni_T, tasma, ayni_eylem, ns);
    return ns;
}

static void fill_rand(const float *lo, const float *hi, int D)
{
    for (int j = 0; j < N_IN; j++) {
        for (int d = 0; d < D; d++) {
            float sp = hi[d] - lo[d];
            xin[j][d] = lo[d] - 0.1f * sp + 1.2f * sp * ((float)(xorshift32() >> 8) / 16777216.0f);
        }
        for (int d = D; d < 8; d++) xin[j][d] = 0.0f;
        pbk_pack(xin[j], win[j]);
    }
}

int main(void)
{
    printf("\r\nsuk_test (swing-up %s: FPGA cekirdegi %s @0x%08X ve ARM; %d ARM agi)\r\n", PBK_AG, PBK_TAG,
           (unsigned)PBK_BASE, KL_N);
#ifndef SUK_HOST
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
    {
        int ep_ = 0, ea = 0, es = 0, eh = 0, en = 0;
        unsigned cmin = 0xFFFFFFFFu, cmax = 0;
        for (int i = 0; i < PBK_GOLD; i++) {
            uint32_t w[2];
            pbk_pack(pbk_gx[i], w);
            ep_ += (w[0] != pbk_gw[i][0]) + (w[1] != pbk_gw[i][1]);
#ifndef SUK_HOST
            int a = fpga_net(pbk_gw[i]);
            ea += a != pbk_ga[i];
            for (int k = 0; k < PBK_A; k++) es += (int32_t)REG(0x18 + 4 * k) != pbk_gs[i][k];
            uint32_t c = REG(0x14);
            if (c < cmin) cmin = c;
            if (c > cmax) cmax = c;
#endif
            eh += PBK_ARM(pbk_gx[i]) != pbk_ga[i];
#ifndef SUK_NO_NEON
            en += PBK_NEON(pbk_gx[i]) != pbk_ga[i];
#endif
        }
        printf("altin %d: paketleme %d, FPGA eylem %d, FPGA puan %d, ARM %d, NEON %d hata; PL sayaci %u-%u cevrim, en cok %u okuma\r\n",
               PBK_GOLD, ep_, ea, es, eh, en, cmin, cmax, maxpoll);
        bad += ep_ + ea + es + eh + en;
    }
    for (int k = 0; k < KL_N; k++) {
        const kl_net_t *n = &kl_nets[k];
        int e = 0, en = 0, er = 0;
        for (int i = 0; i < KL_GOLD; i++) {
            e += n->policy_from_obs(n->gx[i]) != n->ga[i];
#ifndef SUK_NO_NEON
            en += kn_neon[k](n->gx[i]) != n->ga[i];
#endif
        }
#ifndef SUK_NO_NEON
        for (int r = 0; r < N_RAND / N_IN + 1; r++) {
            fill_rand(n->lo, n->hi, n->D);
            for (int j = 0; j < N_IN; j++) er += kn_neon[k](xin[j]) != n->policy_from_obs(xin[j]);
        }
#endif
        printf("k%d %s (bit %d, %d MAC): altin %d -> skaler %d, NEON %d hata; rastgele %d: NEON != skaler %d -> %s\r\n",
               k, n->net_id, n->bits, n->macs, KL_GOLD, e, en, (N_RAND / N_IN + 1) * N_IN, er,
               (e | en | er) ? "KALDI" : "GECTI");
        bad += e + en + er;
    }
#ifndef SUK_HOST
    {
        int er = 0;
        for (int r = 0; r < N_RAND / N_IN + 1; r++) {
            fill_rand(pbk_lo, pbk_hi, PBK_D);
            for (int j = 0; j < N_IN; j++) er += fpga_net(win[j]) != PBK_ARM(xin[j]);
        }
        printf("rastgele %d: FPGA != ARM %d, zaman asimi %u\r\n", (N_RAND / N_IN + 1) * N_IN, er, timeouts);
        bad += er + (int)timeouts;
    }
#endif
    printf("DOGRULUK %s\r\n", bad ? "KALDI" : "GECTI");
    if (bad) { printf("Devam edilmedi. Ciktiyi inceleyin.\r\n"); return 1; }

    /* 2. kapali dongu */
    printf("HIL_BASLA\r\nHIL,yol,ort_R_kart,ort_R_python,R_birebir_python,bolum_suresi_ayni,tasan_bolum,"
           "ep0_eylem_ilk_fark_adimi,ns_adim\r\n");
#ifndef SUK_HOST
    capraz = 0;
    for (int ep = 0; ep < SU_N_EP; ep++) { double R; int T; bolum(fpga_denetimli, ep, &R, &T, NULL); }
    printf("denetimli FPGA dongusu: %d bolumde FPGA != ARM %u adim\r\n", SU_N_EP, capraz);
    double ns_f = hil("fpga", fpga_karar_f, 0);
#endif
    double ns_a = hil("arm_skaler", arm_karar, 1);
#ifndef SUK_NO_NEON
    double ns_n = hil("arm_neon", neon_karar, 2);
#endif
    {
        int af = 0, an = 0;
        for (int ep = 0; ep < SU_N_EP; ep++) {
#ifndef SUK_HOST
            af += same_d(Rk[0][ep], Rk[1][ep]);
#endif
#ifndef SUK_NO_NEON
            an += same_d(Rk[2][ep], Rk[1][ep]);
#endif
        }
        printf("bolum odulu FPGA = ARM skaler %d/100, NEON = ARM skaler %d/100\r\nHIL_BITTI\r\n", af, an);
    }

#ifndef SUK_HOST
    /* 3. sure */
    printf("CSV_BASLA\r\nolcum,ag,bit,mac,ns\r\n");
    double t;
    fill_rand(pbk_lo, pbk_hi, PBK_D);
    BATCHED({ uint32_t w[2]; pbk_pack(xin[i], w); sink = (int)(w[0] ^ w[1]); }, t);
    printf("paketleme,%s,8,112,%.1f\r\n", PBK_AG, t);
    BATCHED(sink = fpga_net(win[i]), t);
    printf("fpga_ag,%s,8,112,%.1f\r\n", PBK_AG, t);
    BATCHED(sink = fpga_karar(xin[i]), t);
    printf("fpga_karar,%s,8,112,%.1f\r\n", PBK_AG, t);
    for (int k = 0; k < KL_N; k++) {
        const kl_net_t *n = &kl_nets[k];
        fill_rand(n->lo, n->hi, n->D);
        BATCHED(sink = n->policy_from_obs(xin[i]), t);
        printf("arm_skaler_karar,%s,%d,%d,%.1f\r\n", n->net_id, n->bits, n->macs, t);
        BATCHED(sink = kn_neon[k](xin[i]), t);
        printf("arm_neon_karar,%s,%d,%d,%.1f\r\n", n->net_id, n->bits, n->macs, t);
    }
    {
        static double S[N_IN][4];
        for (int j = 0; j < N_IN; j++) memcpy(S[j], su_x0[j % SU_N_EP], sizeof S[j]);
        BATCHED({ double s[4]; memcpy(s, S[i], sizeof s); sink = su_step(s, i & 1); dsink = s[3]; }, t);
        printf("fizik_adim,-,0,0,%.1f\r\n", t);
    }
    printf("dongu_fpga,%s,8,112,%.1f\r\ndongu_arm_skaler,%s,8,112,%.1f\r\ndongu_arm_neon,%s,8,112,%.1f\r\n",
           PBK_AG, ns_f, PBK_AG, ns_a, PBK_AG, ns_n);
    printf("en_cok_okuma,-,0,0,%u\r\nCSV_BITTI\r\n", maxpoll);
#else
    (void)ns_a;
#ifndef SUK_NO_NEON
    (void)ns_n;
#endif
    (void)dsink; (void)sink; (void)win; (void)bt;
#endif
    printf("SUK BITTI\r\n");
    return 0;
}
