/* Pendubot (6 Nm) 8 bit MLP FPGA'da (cekirdek + AXI-Lite kabugu, gen/gen_pbk.py) ve ARM'da. Ag: PBK_AG (pbk_table.h);
 * 64 noronlu ag (pb_64_v, platform arty_pbk) ya da gurbuz 64x32 (pb_6432_v, platform arty_pbk2).
 * Platform: arty_pbk (bitstream'li). -O2, -ffast-math YOK. UserConfig > Libraries'e "m" eklenmeli (sin/cos/atan).
 * Kayit haritasi: 0x00/0x04 nicemli giris (int8, kelime k bayt j = q_(4k+j)), 0x04 baslatir; 0x10 bit 31 gecerli,
 * 3:0 eylem; 0x14 PL cevrim sayaci; 0x18-0x38 puan 0..8 (ham ap_fixed<32,16>).
 * 1. Dogruluk (gecmezse devam edilmez): 400 altin gozlem (200 rastgele + 200 kapali dongu yorungesinden): ARM
 *    paketleme = Python kelimeleri; FPGA eylemi ve 9 puan = Python; ARM skaler ve NEON eylemi = Python. 10.000 rastgele
 *    gozlemde FPGA karari = ARM karari.
 * 2. Kapali dongu (fizik ARM'da, karar FPGA'da): 100 test bolumu; her adimda FPGA eylemi ARM skaler eylemiyle
 *    karsilastirilir (fark sayisi 0 olmali). Bolum odulu ve basari Python ile; FPGA dongusu ARM skaler dongusuyle her
 *    bolumde bit bit ayni olmali (ayni eylemler, ayni newlib fizigi).
 * 3. Sure (100'luk grup medyani / 100): paketleme, FPGA ag (hazir kelimeler), FPGA karar (paketleme dahil), ARM skaler,
 *    NEON; RK4 adimi; kapali dongude adim basina toplam (FPGA, ARM skaler, NEON).
 * Tahmin bu programdan once yazildi: docs/pbk_tahmin.md. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "xparameters.h"
#include "pbk_table.h"
#include "pb_fizik.h"
#include "pb_data.h"
#ifndef PBK_AG
#define PBK_AG "pendubot_t6_K-64_b8_m_s0"
#endif

#ifndef XPAR_CPU_CORE_CLOCK_FREQ_HZ
#define XPAR_CPU_CORE_CLOCK_FREQ_HZ XPAR_CPU_CORTEXA9_CORE_CLOCK_FREQ_HZ
#endif
#define REG(off) (*(volatile uint32_t *)(uintptr_t)(PBK_BASE + (off)))
#define VALID   0x80000000u
#define POLL_MAX 1000
#define GT_LO   (*(volatile uint32_t *)0xF8F00200u)
#define GT_HI   (*(volatile uint32_t *)0xF8F00204u)
#define GT_CTRL (*(volatile uint32_t *)0xF8F00208u)

#define N_IN    1024
#define N_BATCH 100
#define BATCH   100
#define N_RAND  10000

static double ns_per_tick;
static uint32_t bt[N_BATCH > PB_N_EP ? N_BATCH : PB_N_EP];
static float xin[N_IN][8];
static uint32_t win[N_IN][2];
static volatile int sink;
static volatile double dsink;
static unsigned maxpoll, timeouts;

static inline uint64_t gt_read(void)
{
    uint32_t hi, lo, hi2;
    do { hi = GT_HI; lo = GT_LO; hi2 = GT_HI; } while (hi != hi2);
    return ((uint64_t)hi << 32) | lo;
}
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
static int arm_karar(const float *x) { return PBK_ARM(x); }
static int neon_karar(const float *x) { return PBK_NEON(x); }
static int fpga_karar_f(const float *x) { return fpga_karar(x); }

static int same_d(double a, double b) { return memcmp(&a, &b, sizeof a) == 0; }

static unsigned capraz;   /* kapali dongude FPGA != ARM adim sayisi (yalnizca denetimli kosuda) */
static int fpga_denetimli(const float *x)
{
    int a = fpga_karar(x);
    if (a != PBK_ARM(x)) capraz++;
    return a;
}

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
        if (a < 0) a = 4;   /* zaman asimi: sifir tork (sayilir, dogruluk KALDI olur) */
        if (eylem) eylem[t] = (uint8_t)a;
        pb_adim(pb_par, s, PB_TMAX * (double)(a - 4) / 4.0, PB_DT);
        r += pb_odul(s, PB_HC);
        if (t >= PB_T - 200 && !(pb_yukseklik(pb_par, s) >= esik)) ok = 0;
    }
    *R = r; *bas = ok;
    memcpy(son, s, sizeof s);
}

static double Rk[3][PB_N_EP];
static uint8_t eyl[PB_T];

/* 100 bolum; ozet satiri; dongu ns / adim */
static double hil(const char *yol, int (*pol)(const float *), int sira)
{
    const pb_pol_t *P = &pb_pol[0];
    int ayni_R = 0, bas_k = 0, bas_ayni = 0, ayni_eylem = 0;
    double sR = 0;
    for (int ep = 0; ep < PB_N_EP; ep++) {
        double R, son[4];
        int b;
        uint64_t t0 = gt_read();
        bolum(pol, ep, &R, &b, son, eyl);
        bt[ep] = (uint32_t)(gt_read() - t0);
        Rk[sira][ep] = R;
        sR += R; ayni_R += same_d(R, P->R[ep]); bas_k += b; bas_ayni += b == P->bas[ep];
        int ilk = PB_T;
        for (int t = 0; t < PB_T; t++) if (eyl[t] != pb_eylem0[ep][t]) { ilk = t; break; }
        ayni_eylem += ilk == PB_T;
    }
    double ns = med(PB_N_EP, PB_T);
    double sp = 0; int bp = 0;
    for (int ep = 0; ep < PB_N_EP; ep++) { sp += P->R[ep]; bp += P->bas[ep]; }
    printf("HIL,%s,%.4f,%.4f,%d,%d,%d,%d,%d,%.1f\r\n", yol, sR / PB_N_EP, sp / PB_N_EP, ayni_R, ayni_eylem, bas_k, bp,
           bas_ayni, ns);
    return ns;
}

static void fill_rand(void)
{
    for (int j = 0; j < N_IN; j++) {
        for (int d = 0; d < PBK_D; d++) {
            float sp = pbk_hi[d] - pbk_lo[d];
            xin[j][d] = pbk_lo[d] - 0.1f * sp + 1.2f * sp * ((float)(xorshift32() >> 8) / 16777216.0f);
        }
        for (int d = PBK_D; d < 8; d++) xin[j][d] = 0.0f;
        pbk_pack(xin[j], win[j]);
    }
}

int main(void)
{
    printf("\r\npbk_test (Pendubot %s: FPGA cekirdegi %s @0x%08X ve ARM)\r\n", PBK_AG, PBK_TAG, (unsigned)PBK_BASE);
    uint32_t ctrl = GT_CTRL;
    if (!(ctrl & 1u)) { GT_CTRL = ctrl | 1u; printf("global timer kapaliydi, acildi\r\n"); }
    ns_per_tick = 1e9 / ((double)XPAR_CPU_CORE_CLOCK_FREQ_HZ / 2.0 / (double)(((GT_CTRL >> 8) & 0xFFu) + 1u));
#if defined(__OPTIMIZE__)
    printf("derleyici iyilestirmesi acik (__OPTIMIZE__); seviye UserConfig'de\r\n");
#else
    printf("UYARI: -O0 ile derlenmis, sureler gecersiz. UserConfig'de -O2 secin.\r\n");
#endif

    /* 1. dogruluk */
    int ep_ = 0, ea = 0, es = 0, eh = 0, en = 0;
    unsigned cmin = 0xFFFFFFFFu, cmax = 0;
    for (int i = 0; i < PBK_GOLD; i++) {
        uint32_t w[2];
        pbk_pack(pbk_gx[i], w);
        ep_ += (w[0] != pbk_gw[i][0]) + (w[1] != pbk_gw[i][1]);
        int a = fpga_net(pbk_gw[i]);
        ea += a != pbk_ga[i];
        for (int k = 0; k < PBK_A; k++) es += (int32_t)REG(0x18 + 4 * k) != pbk_gs[i][k];
        uint32_t c = REG(0x14);
        if (c < cmin) cmin = c;
        if (c > cmax) cmax = c;
        eh += PBK_ARM(pbk_gx[i]) != pbk_ga[i];
        en += PBK_NEON(pbk_gx[i]) != pbk_ga[i];
    }
    printf("altin %d: paketleme %d, FPGA eylem %d, FPGA puan %d, ARM %d, NEON %d hata; PL sayaci %u-%u cevrim, en cok %u okuma\r\n",
           PBK_GOLD, ep_, ea, es, eh, en, cmin, cmax, maxpoll);
    int er = 0, ern = 0;
    for (int r = 0; r < N_RAND / N_IN + 1; r++) {
        fill_rand();
        for (int j = 0; j < N_IN; j++) {
            int a = PBK_ARM(xin[j]);
            er += fpga_net(win[j]) != a;
            ern += PBK_NEON(xin[j]) != a;
        }
    }
    printf("rastgele %d: FPGA != ARM %d, NEON != ARM %d, zaman asimi %u\r\n", (N_RAND / N_IN + 1) * N_IN, er, ern, timeouts);
    int bad = ep_ + ea + es + eh + en + er + ern + (int)timeouts;
    printf("DOGRULUK %s\r\n", bad ? "KALDI" : "GECTI");
    if (bad) { printf("Devam edilmedi. Ciktiyi inceleyin.\r\n"); return 1; }

    /* 2. kapali dongu */
    printf("HIL_BASLA\r\nHIL,yol,ort_R_kart,ort_R_python,R_birebir_python,eylem_dizisi_birebir_python,basari_kart,"
           "basari_python,basari_ayni,ns_adim\r\n");
    capraz = 0;
    for (int ep = 0; ep < PB_N_EP; ep++) { double R, son[4]; int b; bolum(fpga_denetimli, ep, &R, &b, son, NULL); }
    printf("denetimli FPGA dongusu: %d x %d adimda FPGA != ARM %u\r\n", PB_N_EP, PB_T, capraz);
    double ns_f = hil("fpga", fpga_karar_f, 0);
    double ns_a = hil("arm_skaler", arm_karar, 1);
    double ns_n = hil("arm_neon", neon_karar, 2);
    int af = 0, an = 0;
    for (int ep = 0; ep < PB_N_EP; ep++) { af += same_d(Rk[0][ep], Rk[1][ep]); an += same_d(Rk[2][ep], Rk[1][ep]); }
    printf("bolum odulu FPGA = ARM skaler %d/100, NEON = ARM skaler %d/100\r\nHIL_BITTI\r\n", af, an);

    /* 3. sure */
    printf("CSV_BASLA\r\nolcum,ns\r\n");
    fill_rand();
    double t;
    BATCHED({ uint32_t w[2]; pbk_pack(xin[i], w); sink = (int)(w[0] ^ w[1]); }, t);
    printf("paketleme,%.1f\r\n", t);
    BATCHED(sink = fpga_net(win[i]), t);
    printf("fpga_ag,%.1f\r\n", t);
    BATCHED(sink = fpga_karar(xin[i]), t);
    printf("fpga_karar,%.1f\r\n", t);
    BATCHED(sink = PBK_ARM(xin[i]), t);
    printf("arm_skaler_karar,%.1f\r\n", t);
    BATCHED(sink = PBK_NEON(xin[i]), t);
    printf("arm_neon_karar,%.1f\r\n", t);
    {
        static double S[N_IN][4];
        for (int j = 0; j < N_IN; j++) memcpy(S[j], pb_fiz_s[j % PB_N_FIZ], sizeof S[j]);
        BATCHED({ double s[4]; memcpy(s, S[i], sizeof s); pb_adim(pb_par, s, pb_fiz_u[i % PB_N_FIZ], PB_DT); dsink = s[3]; }, t);
        printf("rk4_adim,%.1f\r\n", t);
    }
    printf("dongu_fpga,%.1f\r\ndongu_arm_skaler,%.1f\r\ndongu_arm_neon,%.1f\r\n", ns_f, ns_a, ns_n);
    printf("en_cok_okuma,%u\r\nCSV_BITTI\r\n", maxpoll);
    printf("PBK BITTI\r\n");
    return 0;
}
