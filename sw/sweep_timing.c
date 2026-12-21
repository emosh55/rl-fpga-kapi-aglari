/* H4 kesisim taramasi: farkli boyutlu kapi aglarinin ARM'de (C) karar suresi + hizli termometre.
 * Sadece PS (arty_ps, bitstream yok). Dosyalar: sw/sweep_timing.c, sw/thermo.h, sw/thermo_fast.h,
 * gen/out/sweep/ altindaki her sey. -O2, -ffast-math YOK.
 * 1. Dogruluk: her ag 64 altin vektor (puan + eylem); hizli termometre = thermo.h, 20000 gozlem + uc degerler.
 * 2. Sure (100'luk grup medyani / 100): her ag icin policy(); iki termometre. Fonksiyon isaretcisiyle
 *    cagrilir (birkac ns ek); egitilmis 2x128 aglar bugunku dogrudan olcumle (643.7 / 535.9) kalibre eder. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "xparameters.h"
#include "thermo.h"
#include "thermo_fast.h"
#include "sweep_table.h"

#ifndef XPAR_CPU_CORE_CLOCK_FREQ_HZ
#define XPAR_CPU_CORE_CLOCK_FREQ_HZ XPAR_CPU_CORTEXA9_CORE_CLOCK_FREQ_HZ
#endif
#define GT_LO   (*(volatile uint32_t *)0xF8F00200u)
#define GT_HI   (*(volatile uint32_t *)0xF8F00204u)
#define GT_CTRL (*(volatile uint32_t *)0xF8F00208u)

#define N_IN    1024
#define N_BATCH 100
#define BATCH   100

static double ns_per_tick;
static uint32_t bt[N_BATCH];
static uint32_t win[N_IN][3];
static float xin[N_IN][6];
static uint32_t keys[6 * 16];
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
static double med_ns(void)
{
    qsort(bt, N_BATCH, sizeof bt[0], cmp_u32);
    return bt[N_BATCH / 2] * ns_per_tick / BATCH;
}
static void rand_obs(const float *T, int D, float *x)
{
    for (int d = 0; d < D; d++) {
        float lo = T[d * 16], hi = T[d * 16 + 15], sp = hi - lo;
        x[d] = lo - 0.1f * sp + 1.2f * sp * ((float)(xorshift32() >> 8) / 16777216.0f);
    }
}

static int check_net(const sweep_net_t *n)
{
    int bad = 0, s[3];
    for (int i = 0; i < SWEEP_GOLD; i++) {
        n->scores(n->gin[i], s);
        int ok = n->policy(n->gin[i]) == n->ga[i];
        for (int k = 0; k < n->A; k++) ok &= s[k] == n->gs[i][k];
        bad += !ok;
    }
    return bad;
}

static int check_thermo(const float *T, int D)
{
    int bad = 0;
    uint32_t a[3], b[3];
    float x[6];
    thermo_fast_keys(T, D * 16, keys);
    for (int i = 0; i < 20000 + D * 16 + 2; i++) {
        rand_obs(T, D, x);
        if (i >= 20000 && i < 20000 + D * 16) x[(i - 20000) / 16] = T[i - 20000];  /* tam esik: 0 vermeli */
        if (i == 20000 + D * 16) for (int d = 0; d < D; d++) x[d] = -0.0f;
        if (i == 20000 + D * 16 + 1) for (int d = 0; d < D; d++) x[d] = 0.0f;
        thermo_encode(x, D, 16, T, a);
        thermo_encode_fast(x, D, 16, keys, b);
        for (int w = 0; w < (D * 16 + 31) / 32; w++) bad += a[w] != b[w];
    }
    return bad;
}

static void time_thermo(const char *task, const float *T, int D)
{
    for (int j = 0; j < N_IN; j++) rand_obs(T, D, xin[j]);
    thermo_fast_keys(T, D * 16, keys);
    uint32_t w[3];
    for (int b = 0; b < N_BATCH; b++) {
        uint64_t t0 = gt_read();
        for (int q = 0; q < BATCH; q++) { thermo_encode(xin[(b * BATCH + q) & (N_IN - 1)], D, 16, T, w); sink = (int)w[0]; }
        bt[b] = (uint32_t)(gt_read() - t0);
    }
    double slow = med_ns();
    for (int b = 0; b < N_BATCH; b++) {
        uint64_t t0 = gt_read();
        for (int q = 0; q < BATCH; q++) { thermo_encode_fast(xin[(b * BATCH + q) & (N_IN - 1)], D, 16, keys, w); sink = (int)w[0]; }
        bt[b] = (uint32_t)(gt_read() - t0);
    }
    printf("TERMO %s D=%d: eski %.1f ns, hizli %.1f ns\r\n", task, D, slow, med_ns());
}

int main(void)
{
    printf("\r\nsweep_timing (H4 kesisim taramasi)\r\n");
    uint32_t ctrl = GT_CTRL;
    if (!(ctrl & 1u)) { GT_CTRL = ctrl | 1u; printf("global timer kapaliydi, acildi\r\n"); }
    ns_per_tick = 1e9 / ((double)XPAR_CPU_CORE_CLOCK_FREQ_HZ / 2.0 / (double)(((GT_CTRL >> 8) & 0xFFu) + 1u));

    int bad = 0;
    for (int i = 0; i < SWEEP_N; i++) {
        int e = check_net(&sweep_nets[i]);
        if (e) printf("HATA %s %s: %d/%d vektor\r\n", sweep_nets[i].task, sweep_nets[i].net_id, e, SWEEP_GOLD);
        bad += e;
    }
    int ia = 0;  /* ilk Acrobot agi (D=6); termometre her gorev icin bir kez */
    while (ia < SWEEP_N - 1 && sweep_nets[ia].D == sweep_nets[0].D) ia++;
    int tb = check_thermo(sweep_nets[0].thresholds, sweep_nets[0].D) + check_thermo(sweep_nets[ia].thresholds, sweep_nets[ia].D);
    printf("Dogruluk: %d ag x %d vektor, %d hata; hizli termometre %d fark\r\n", SWEEP_N, SWEEP_GOLD, bad, tb);
    if (bad || tb) { printf("DOGRULUK KALDI: sureler olculmedi. Ciktiyi inceleyin.\r\n"); return 1; }

    time_thermo(sweep_nets[0].task, sweep_nets[0].thresholds, sweep_nets[0].D);
    time_thermo(sweep_nets[ia].task, sweep_nets[ia].thresholds, sweep_nets[ia].D);

    printf("CSV_BASLA\r\ntask,net_id,W,gates_total,gates_used,policy_ns\r\n");
    for (int i = 0; i < SWEEP_N; i++) {
        const sweep_net_t *n = &sweep_nets[i];
        for (int j = 0; j < N_IN; j++) {
            rand_obs(n->thresholds, n->D, xin[j]);
            thermo_encode(xin[j], n->D, 16, n->thresholds, win[j]);
        }
        for (int j = 0; j < 2000; j++) sink = n->policy(win[j & (N_IN - 1)]);
        for (int b = 0; b < N_BATCH; b++) {
            uint64_t t0 = gt_read();
            for (int q = 0; q < BATCH; q++) sink = n->policy(win[(b * BATCH + q) & (N_IN - 1)]);
            bt[b] = (uint32_t)(gt_read() - t0);
        }
        printf("%s,%s,%d,%d,%d,%.1f\r\n", n->task, n->net_id, n->W, n->gates_total, n->gates_used, med_ns());
    }
    printf("CSV_BITTI\r\nSWEEP BITTI\r\n");
    return 0;
}
