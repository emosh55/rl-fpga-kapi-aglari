/* Pendubot demo kayitlari (kartta): ayni senaryolarda iki gurbuz politika, durumlar seri porttan.
 *   sol (pol 0): gurbuz 8 bit 64    (pendubot_t6r_K-64_b8_m_s0), karar NEON'da (k1_policy_neon)
 *   sag (pol 1): gurbuz 8 bit 64x32 (pendubot_t6r_K-64x32_b8_m_s0), karar FPGA cekirdeginde (hk_pb_6432_v @0x43C00000)
 * Her karar ayrica ARM skaler C ile hesaplanir; farkli olan karar sayisi (capraz) 0 olmali.
 * Benzetim: yarismanin robustness_v2 benzetimi (sw/pb_demo_fizik.h; train/pendubot_demo.py ile ayni islem sirasi),
 * x0 = 0, dt 0.002, 10 s, 100 Hz kontrol. Senaryolar gen/out/pbdemo/pb_demo_data.h: 144 tek itme (sabit sira) + yarismanin
 * 210 model bolumu.
 * Platform arty_pbk2 (64x32 cekirdegi, dunku bitstream). -O2, -ffast-math YOK, UserConfig > Libraries'e "m".
 * Cikti (115200 baud, ~1 MB, ~2 dakika):
 *   E,<senaryo>,<pol>,<basari>,<capraz>,<q1>,<q2>,<q1'>,<q2'>   son durum, double'in 64 bitlik onaltilik hali
 *   F,<senaryo>,<pol>,<parca>,<kareler>,<toplam>   kare = q1 ve q2'nin 12 bitlik kodu (3 onaltilik hane; 4096 kod =
 *                                                   2 pi), 25 Hz; toplam = kodlar + senaryo + pol + parca (mod 65536)
 * Bilgisayarda: gcc -O2 -ffp-contract=off -DPBD_HOST ... -lm (FPGA ve NEON yerine skaler C, sure yok);
 * gen/check_pb_demo.py bunu Python'la bit bit karsilastirir; ayrica -DPBD_HOST -DPBD_NEON ile arm-linux-gnueabihf-gcc
 * (kart bayraklari) + qemu-arm: gercek NEON, ARM libm. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#ifndef PBD_HOST
#include "xparameters.h"
#endif
#include "pbk_table.h"       /* 64x32: pbk_pack, PBK_BASE, altin vektorler, k0_* */
#include "klasik_table.h"    /* 64 altin vektorler k1_gx / k1_ga */
#include "k1_neon.h"
#include "pb_demo_fizik.h"
#include "pb_demo_data.h"

#define K_PARCA 64           /* bir F satirindaki kare */
#define POLL_MAX 1000
#define N_IN 1024
#define N_BATCH 100
#define BATCH 100

static unsigned maxpoll, timeouts;
static volatile int sink;

#ifndef PBD_HOST
#ifndef XPAR_CPU_CORE_CLOCK_FREQ_HZ
#define XPAR_CPU_CORE_CLOCK_FREQ_HZ XPAR_CPU_CORTEXA9_CORE_CLOCK_FREQ_HZ
#endif
#define REG(off) (*(volatile uint32_t *)(uintptr_t)(PBK_BASE + (off)))
#define VALID   0x80000000u
#define GT_LO   (*(volatile uint32_t *)0xF8F00200u)
#define GT_HI   (*(volatile uint32_t *)0xF8F00204u)
#define GT_CTRL (*(volatile uint32_t *)0xF8F00208u)
static double ns_per_tick;
static uint32_t bt[N_BATCH];
static float xin[N_IN][8];

static inline uint64_t gt_read(void)
{
    uint32_t hi, lo, hi2;
    do { hi = GT_HI; lo = GT_LO; hi2 = GT_HI; } while (hi != hi2);
    return ((uint64_t)hi << 32) | lo;
}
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
static uint32_t rng = 0x2545F491u;
static inline uint32_t xorshift32(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }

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
#define NEON64(x)   k1_policy_neon(x)
#define NEON6432(x) k0_policy_neon(x)
#else
/* bilgisayar: FPGA yerine paketleme + skaler 64x32, NEON yerine skaler */
static inline int fpga_karar(const float *x)
{
    uint32_t w[2];
    pbk_pack(x, w);
    sink = (int)(w[0] ^ w[1]);
    return k0_policy_from_obs(x);
}
#ifdef PBD_NEON            /* qemu-arm: gercek NEON */
#define NEON64(x)   k1_policy_neon(x)
#define NEON6432(x) k0_policy_neon(x)
#else
#define NEON64(x)   k1_policy_from_obs(x)
#define NEON6432(x) k0_policy_from_obs(x)
#endif
#endif

static double darbe[PBD_NDARBE];
static uint16_t kod[PBD_NKARE][2];
static char satir[16 + K_PARCA * 6 + 16];
static const char HEX[] = "0123456789ABCDEF";

/* aci -> 12 bitlik kod: floor(q 4096 / (2 pi) + 0.5) mod 4096 (Python: gen/pb_demo_oku.py kodla) */
static inline uint16_t acikod(double q)
{
    const double K = 4096.0 / (2.0 * M_PI);
    long k = (long)floor(q * K + 0.5);
    return (uint16_t)((unsigned long)k & 0xFFFu);
}

static void yaz_hex64(double v)
{
    uint64_t u;
    memcpy(&u, &v, sizeof u);
    printf(",%08lX%08lX", (unsigned long)(u >> 32), (unsigned long)(u & 0xFFFFFFFFu));
}

/* bir bolum: senaryo e, politika pol; son durum xf, farkli karar sayisi */
static void bolum(int e, int pol, double xf[4], unsigned *capraz)
{
    const double *p = pbd_par[e];
    const double t_p = pbd_itm[e][0], s = pbd_itm[e][1], A = pbd_itm[e][2];
    for (int i = 0; i < PBD_NDARBE; i++) darbe[i] = A != 0.0 ? pbd_itme(i, t_p, A, s) : 0.0;
    double x[4] = {0.0, 0.0, 0.0, 0.0}, u_son = 0.0, u = 0.0, t = 0.0;
    int nk = 0;
    kod[nk][0] = acikod(x[0]); kod[nk][1] = acikod(x[1]); nk++;
    for (int i = 0; i < PBD_NADIM; i++) {
        if (i % 5 == 0) {
            float o[6];
            pbd_gozlem(x, o);
            int a, ref;
            if (pol == 0) {
                a = NEON64(o);
                ref = k1_policy_from_obs(o);
            } else {
                a = fpga_karar(o);
                ref = k0_policy_from_obs(o);
            }
            if (a != ref) { (*capraz)++; a = ref; }   /* zaman asimi ya da fark: sayilir, dogruluk KALDI olur */
            u = PBD_TMAX * (double)(a - 4) / 4.0;
        }
        double nu = u_son + 1.0 * (u - u_son);
        nu = nu + 0.0;
        if (nu < -PBD_TMAX) nu = -PBD_TMAX;
        else if (nu > PBD_TMAX) nu = PBD_TMAX;
        int pi_ = (int)(t / PBD_DT);
        if (pi_ < PBD_NDARBE) nu = nu + darbe[pi_];
        pbd_adim(p, x, nu);
        t += PBD_DT;
        u_son = nu;
        if ((i + 1) % PBD_KAYIT == 0 && nk < PBD_NKARE) { kod[nk][0] = acikod(x[0]); kod[nk][1] = acikod(x[1]); nk++; }
    }
    memcpy(xf, x, sizeof x);
}

static void yaz_kareler(int e, int pol)
{
    for (int c = 0; c * K_PARCA < PBD_NKARE; c++) {
        int n = 0;
        unsigned top = (unsigned)(e + pol + c);
        for (int k = c * K_PARCA; k < PBD_NKARE && k < (c + 1) * K_PARCA; k++) {
            for (int j = 0; j < 2; j++) {
                unsigned v = kod[k][j];
                top += v;
                satir[n++] = HEX[(v >> 8) & 0xF];
                satir[n++] = HEX[(v >> 4) & 0xF];
                satir[n++] = HEX[v & 0xF];
            }
        }
        satir[n] = 0;
        printf("F,%d,%d,%d,%s,%04X\r\n", e, pol, c, satir, top & 0xFFFFu);
    }
}

int main(void)
{
    printf("\r\npb_demo (Pendubot demo kayitlari: sol 64 NEON, sag 64x32 FPGA %s @0x%08X)\r\n", PBK_TAG,
           (unsigned)PBK_BASE);
#ifndef PBD_HOST
    uint32_t ctrl = GT_CTRL;
    if (!(ctrl & 1u)) { GT_CTRL = ctrl | 1u; printf("global timer kapaliydi, acildi\r\n"); }
    ns_per_tick = 1e9 / ((double)XPAR_CPU_CORE_CLOCK_FREQ_HZ / 2.0 / (double)(((GT_CTRL >> 8) & 0xFFu) + 1u));
#if defined(__OPTIMIZE__)
    printf("derleyici iyilestirmesi acik (__OPTIMIZE__); seviye UserConfig'de\r\n");
#else
    printf("UYARI: -O0 ile derlenmis, sureler gecersiz. UserConfig'de -O2 secin.\r\n");
#endif
#endif

    /* 1. dogruluk: altin vektorler (64x32: FPGA, skaler, NEON; 64: skaler, NEON) */
    int ep_ = 0, ea = 0, es = 0, en = 0, e1 = 0, e1n = 0;
    for (int i = 0; i < PBK_GOLD; i++) {
        uint32_t w[2];
        pbk_pack(pbk_gx[i], w);
        ep_ += (w[0] != pbk_gw[i][0]) + (w[1] != pbk_gw[i][1]);
#ifndef PBD_HOST
        ea += fpga_net(pbk_gw[i]) != pbk_ga[i];
#endif
        es += k0_policy_from_obs(pbk_gx[i]) != pbk_ga[i];
        en += NEON6432(pbk_gx[i]) != pbk_ga[i];
    }
    for (int i = 0; i < KL_GOLD; i++) {
        e1 += k1_policy_from_obs(k1_gx[i]) != k1_ga[i];
        e1n += NEON64(k1_gx[i]) != k1_ga[i];
    }
    printf("altin 64x32 %d: paketleme %d, FPGA %d, skaler %d, NEON %d hata; altin 64 %d: skaler %d, NEON %d hata; "
           "zaman asimi %u\r\n", PBK_GOLD, ep_, ea, es, en, KL_GOLD, e1, e1n, timeouts);
    if (ep_ + ea + es + en + e1 + e1n + (int)timeouts) {
        printf("DOGRULUK KALDI. Devam edilmedi. Ciktiyi inceleyin.\r\n");
        return 1;
    }
    printf("DOGRULUK GECTI\r\n");

    /* 2. senaryolar */
    printf("PBD_BASLA,%d,%d,%d,%d\r\n", PBD_NS, PBD_N_ITME, PBD_NKARE, PBD_KAYIT);
    unsigned capraz[2] = {0, 0};
    int bas[2][2] = {{0, 0}, {0, 0}};    /* [pol][0 itme, 1 model] */
    double bek[2][2] = {{0, 0}, {0, 0}};
    for (int e = 0; e < PBD_NS; e++) {
        for (int pol = 0; pol < 2; pol++) {
            double xf[4];
            unsigned c = 0;
            bolum(e, pol, xf, &c);
            capraz[pol] += c;
            int b = pbd_basari(xf);
            bas[pol][e >= PBD_N_ITME] += b;
            bek[pol][e >= PBD_N_ITME] += pbd_bek[e][pol] / 16.0;
            printf("E,%d,%d,%d,%u", e, pol, b, c);
            for (int k = 0; k < 4; k++) yaz_hex64(xf[k]);
            printf("\r\n");
            yaz_kareler(e, pol);
        }
        if ((e + 1) % 24 == 0 || e + 1 == PBD_NS) printf("ilerleme %d/%d\r\n", e + 1, PBD_NS);
    }
    printf("PBD_BITTI\r\n");
    printf("OZET,itme,%d,64,%d,64x32,%d,bulut_beklenen,%.1f,%.1f\r\n", PBD_N_ITME, bas[0][0], bas[1][0], bek[0][0],
           bek[1][0]);
    printf("OZET,model,%d,64,%d,64x32,%d,bulut_beklenen,%.1f,%.1f\r\n", PBD_NS - PBD_N_ITME, bas[0][1], bas[1][1],
           bek[0][1], bek[1][1]);
    printf("OZET,capraz,64_NEON,%u,64x32_FPGA,%u,zaman_asimi,%u,en_cok_okuma,%u\r\n", capraz[0], capraz[1], timeouts,
           maxpoll);
    printf("DOGRULUK %s\r\n", capraz[0] + capraz[1] + timeouts ? "KALDI" : "GECTI");

    /* 3. karar sureleri (100'luk grup medyani / 100) */
#ifndef PBD_HOST
    for (int j = 0; j < N_IN; j++) {
        for (int d = 0; d < PBK_D; d++) {
            float sp = pbk_hi[d] - pbk_lo[d];
            xin[j][d] = pbk_lo[d] - 0.1f * sp + 1.2f * sp * ((float)(xorshift32() >> 8) / 16777216.0f);
        }
        for (int d = PBK_D; d < 8; d++) xin[j][d] = 0.0f;
    }
    double t;
    printf("CSV_BASLA\r\nolcum,ns\r\n");
    BATCHED(sink = NEON64(xin[i]), t);
    printf("neon_64_karar,%.1f\r\n", t);
    BATCHED(sink = fpga_karar(xin[i]), t);
    printf("fpga_64x32_karar,%.1f\r\n", t);
    BATCHED(sink = NEON6432(xin[i]), t);
    printf("neon_64x32_karar,%.1f\r\n", t);
    BATCHED(sink = k1_policy_from_obs(xin[i]), t);
    printf("skaler_64_karar,%.1f\r\n", t);
    BATCHED(sink = k0_policy_from_obs(xin[i]), t);
    printf("skaler_64x32_karar,%.1f\r\n", t);
    printf("en_cok_okuma,%u\r\nzaman_asimi,%u\r\nCSV_BITTI\r\n", maxpoll, timeouts);
#else
    printf("PBD_HOST: sure olcumu yok\r\n");
#endif
    printf("PBD BITTI\r\n");
    return 0;
}
