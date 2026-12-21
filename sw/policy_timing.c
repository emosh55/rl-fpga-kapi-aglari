/* Gun 3-4: kapi agi politikasinin ARM'de (C) karar suresi. H4'te FPGA yoluyla kiyaslanir:
 *   FPGA yolu = termometre (ARM) + loopback islemi (W=2 623 ns, W=3 835 ns, docs/loopback_olcum.md)
 *   ARM yolu  = cp_policy_from_obs / ac_policy_from_obs (termometre dahil)
 * Sadece PS kullanir: FPGA'ya bitstream gerekmez (arty_ps platformu yeter, PL'e hic erisilmez).
 * Vitis'e kopyalanacak dosyalar (hepsi ayni src klasorune):
 *   sw/policy_timing.c, sw/thermo.h, gen/out/board/ altindaki 4 politika dosyasi ve golden_board.h
 * Derleme: UserConfig optimizasyon -O2 (varsayilan -O0 degil), -ffast-math YOK.
 * 1. Dogruluk: her ag icin 200 altin vektor (contract/golden_*), puanlar ve eylem.
 * 2. Sure: tek karar (zamanlayici yuku 40 ns dahil) ve 100'luk gruplar (grup medyani / 100). */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "xparameters.h"
#include "thermo.h"
#include "cartpole_G-2x128_k16_tau8_s0_policy.h"
#include "acrobot_G-2x128_k16_tau8_s0_policy.h"
#include "golden_board.h"

#ifndef XPAR_CPU_CORE_CLOCK_FREQ_HZ
#define XPAR_CPU_CORE_CLOCK_FREQ_HZ XPAR_CPU_CORTEXA9_CORE_CLOCK_FREQ_HZ
#endif

#define GT_LO   (*(volatile uint32_t *)0xF8F00200u)
#define GT_HI   (*(volatile uint32_t *)0xF8F00204u)
#define GT_CTRL (*(volatile uint32_t *)0xF8F00208u)

#define N_IN    1024          /* farkli girisler (dongude sirayla), 2'nin kuvveti */
#define N_TIME  10000
#define N_BATCH 100
#define BATCH   100

static double ns_per_tick;
static uint32_t dt[N_TIME], srt[N_TIME], bt[N_BATCH];
static uint32_t cp_w[N_IN][CP_POLICY_W], ac_w[N_IN][AC_POLICY_W];
static float cp_x[N_IN][CP_POLICY_D], ac_x[N_IN][AC_POLICY_D];
static volatile int sink;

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

static double stats(const char *name, const uint32_t *v, int n, int per)
{
    for (int i = 0; i < n; i++) srt[i] = v[i];
    qsort(srt, (size_t)n, sizeof srt[0], cmp_u32);
    double k = ns_per_tick / per;
    double med = srt[n / 2] * k;
    printf("  %-34s ns: min=%.1f med=%.1f p99=%.1f max=%.1f\r\n", name,
           srt[0] * k, med, srt[(n * 99) / 100] * k, srt[n - 1] * k);
    return med;
}

/* Esik araligindan rastgele gozlem (golden.py ile ayni aralik: min - %10, max + %10) */
static void rand_obs(const float *T, int D, int K, float *x)
{
    for (int d = 0; d < D; d++) {
        float lo = T[d * K], hi = T[d * K + K - 1], sp = hi - lo;
        float u = (float)(xorshift32() >> 8) / 16777216.0f;
        x[d] = lo - 0.1f * sp + 1.2f * sp * u;
    }
}

static int check(void)
{
    int bad = 0, s[3];
    for (int i = 0; i < CP_GOLD_N; i++) {
        cp_policy_scores(cp_gold_in[i], s);
        int a = cp_policy(cp_gold_in[i]);
        if (a != cp_gold_a[i] || s[0] != cp_gold_s[i][0] || s[1] != cp_gold_s[i][1]) {
            if (bad < 5) printf("  CartPole HATA satir %d: eylem %d beklenen %d\r\n", i, a, cp_gold_a[i]);
            bad++;
        }
    }
    printf("CartPole %s: %d altin vektor, %d hata\r\n", CP_POLICY_NET_ID, CP_GOLD_N, bad);
    int bad2 = 0;
    for (int i = 0; i < AC_GOLD_N; i++) {
        ac_policy_scores(ac_gold_in[i], s);
        int a = ac_policy(ac_gold_in[i]);
        if (a != ac_gold_a[i] || s[0] != ac_gold_s[i][0] || s[1] != ac_gold_s[i][1] || s[2] != ac_gold_s[i][2]) {
            if (bad2 < 5) printf("  Acrobot HATA satir %d: eylem %d beklenen %d\r\n", i, a, ac_gold_a[i]);
            bad2++;
        }
    }
    printf("Acrobot %s: %d altin vektor, %d hata\r\n", AC_POLICY_NET_ID, AC_GOLD_N, bad2);
    return bad + bad2;
}

/* Bir olcum: f'yi i. girisle cagiran makro. Tek cagri ve 100'luk grup. */
#define MEASURE(label, CALL, OUTMED)                                              \
    do {                                                                          \
        for (int i = 0; i < 2000; i++) { int j = i & (N_IN - 1); sink = CALL; }   \
        for (int i = 0; i < N_TIME; i++) {                                        \
            int j = i & (N_IN - 1);                                               \
            uint64_t t0 = gt_read(); sink = CALL; uint64_t t1 = gt_read();        \
            dt[i] = (uint32_t)(t1 - t0);                                          \
        }                                                                         \
        stats(label " tek (yuk dahil)", dt, N_TIME, 1);                           \
        for (int b = 0; b < N_BATCH; b++) {                                       \
            uint64_t t0 = gt_read();                                              \
            for (int q = 0; q < BATCH; q++) { int j = (b * BATCH + q) & (N_IN - 1); sink = CALL; } \
            uint64_t t1 = gt_read();                                              \
            bt[b] = (uint32_t)(t1 - t0);                                          \
        }                                                                         \
        OUTMED = stats(label " grup/100", bt, N_BATCH, BATCH);                    \
    } while (0)

static int thermo_only_cp(int j) { uint32_t w[CP_POLICY_W]; thermo_encode(cp_x[j], CP_POLICY_D, CP_POLICY_K, cp_policy_thresholds, w); return (int)(w[0] ^ w[1]); }
static int thermo_only_ac(int j) { uint32_t w[AC_POLICY_W]; thermo_encode(ac_x[j], AC_POLICY_D, AC_POLICY_K, ac_policy_thresholds, w); return (int)(w[0] ^ w[1] ^ w[2]); }

int main(void)
{
    printf("\r\npolicy_timing (kapi agi, ARM C)\r\n");
    uint32_t ctrl = GT_CTRL;
    if (!(ctrl & 1u)) { GT_CTRL = ctrl | 1u; printf("global timer kapaliydi, acildi\r\n"); }
    double cps = (double)XPAR_CPU_CORE_CLOCK_FREQ_HZ / 2.0 / (double)(((GT_CTRL >> 8) & 0xFFu) + 1u);
    ns_per_tick = 1e9 / cps;
    printf("CPU=%lu Hz  %.3f ns/tick\r\n", (unsigned long)XPAR_CPU_CORE_CLOCK_FREQ_HZ, ns_per_tick);

    if (check()) { printf("DOGRULUK KALDI: sureler olculmedi. Ciktiyi inceleyin.\r\n"); return 1; }

    for (int j = 0; j < N_IN; j++) {
        rand_obs(cp_policy_thresholds, CP_POLICY_D, CP_POLICY_K, cp_x[j]);
        rand_obs(ac_policy_thresholds, AC_POLICY_D, AC_POLICY_K, ac_x[j]);
        thermo_encode(cp_x[j], CP_POLICY_D, CP_POLICY_K, cp_policy_thresholds, cp_w[j]);
        thermo_encode(ac_x[j], AC_POLICY_D, AC_POLICY_K, ac_policy_thresholds, ac_w[j]);
    }

    double cp_th, cp_pol, cp_full, ac_th, ac_pol, ac_full;
    printf("CartPole (W=2):\r\n");
    MEASURE("termometre", thermo_only_cp(j), cp_th);
    MEASURE("ag (policy)", cp_policy(cp_w[j]), cp_pol);
    MEASURE("gozlemden karar", cp_policy_from_obs(cp_x[j]), cp_full);
    printf("Acrobot (W=3):\r\n");
    MEASURE("termometre", thermo_only_ac(j), ac_th);
    MEASURE("ag (policy)", ac_policy(ac_w[j]), ac_pol);
    MEASURE("gozlemden karar", ac_policy_from_obs(ac_x[j]), ac_full);

    printf("OZET (grup medyani / 100, ns):\r\n");
    printf("  CartPole: termometre %.1f, ag %.1f, ARM karar %.1f | FPGA tahmini %.1f + 623.1 = %.1f\r\n",
           cp_th, cp_pol, cp_full, cp_th, cp_th + 623.1);
    printf("  Acrobot : termometre %.1f, ag %.1f, ARM karar %.1f | FPGA tahmini %.1f + 835.4 = %.1f\r\n",
           ac_th, ac_pol, ac_full, ac_th, ac_th + 835.4);
    printf("POLICY_TIMING BITTI\r\n");
    return 0;
}
