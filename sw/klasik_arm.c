/* H3 kart olcumu: klasik ogrenci aglari (dogrusal ve kucuk MLP, 4/8 bit ap_fixed ve float32) ARM'da kac ns surer.
 * Platform: arty_ps (bitstream gerekmez, PL'ye dokunulmaz). -O2, -ffast-math YOK.
 * Tablo: gen/out/klasik/klasik_table.h (gen/gen_klasik_c.py). Nicemli aglar tamsayi aritmetigiyle train/klasik.py'nin
 * ap_fixed benzetimiyle birebir (AP_RND, AP_SAT, tam birikec); float aglar float32, toplama sirasi sabit.
 * 1. Dogruluk (once, hepsi gecmeden sure olculmez): her ag icin 200 altin gozlemde eylem = numpy eylemi.
 * 2. Sure (100'luk grup medyani / 100): gozlem -> eylem (giris olcekleme + nicemleme + ag + argmax), 1024 rastgele
 *    gozlem (esik araliginin %10 disina tasan). Kapi aglarinin ARM ve FPGA karar sureleriyle (M2/M3) ayni yontem. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "xparameters.h"
#include "klasik_table.h"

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
static float xin[N_IN][8];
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

#define BATCHED(EXPR, OUT)                                                       \
    do {                                                                         \
        for (int j = 0; j < 2000; j++) { int i = j & (N_IN - 1); sink = EXPR; }  \
        for (int b = 0; b < N_BATCH; b++) {                                      \
            uint64_t t0 = gt_read();                                             \
            for (int q = 0; q < BATCH; q++) { int i = (b * BATCH + q) & (N_IN - 1); sink = EXPR; } \
            bt[b] = (uint32_t)(gt_read() - t0);                                  \
        }                                                                        \
        OUT = med_ns();                                                          \
    } while (0)

int main(void)
{
    printf("\r\nklasik_arm (H3: klasik ogrenci aglari ARM'da)\r\n");
    uint32_t ctrl = GT_CTRL;
    if (!(ctrl & 1u)) { GT_CTRL = ctrl | 1u; printf("global timer kapaliydi, acildi\r\n"); }
    ns_per_tick = 1e9 / ((double)XPAR_CPU_CORE_CLOCK_FREQ_HZ / 2.0 / (double)(((GT_CTRL >> 8) & 0xFFu) + 1u));
#if defined(__OPTIMIZE__)
    printf("derleyici iyilestirmesi acik (__OPTIMIZE__); seviye UserConfig'de\r\n");
#else
    printf("UYARI: -O0 ile derlenmis, sureler gecersiz. UserConfig'de -O2 secin.\r\n");
#endif

    int bad = 0;
    for (int k = 0; k < KL_N; k++) {
        const kl_net_t *n = &kl_nets[k];
        int e = 0;
        for (int i = 0; i < KL_GOLD; i++) e += n->policy_from_obs(n->gx[i]) != n->ga[i];
        printf("%s %s (bit %d, %d MAC): altin %d -> %d hata -> %s\r\n", n->task, n->net_id, n->bits, n->macs, KL_GOLD,
               e, e ? "KALDI" : "GECTI");
        bad += e;
    }
    if (bad) { printf("DOGRULUK KALDI: sureler olculmedi. Ciktiyi inceleyin.\r\n"); return 1; }

    printf("CSV_BASLA\r\nklasik,task,net_id,bit,MAC,arm_karar_ns\r\n");
    for (int k = 0; k < KL_N; k++) {
        const kl_net_t *n = &kl_nets[k];
        for (int j = 0; j < N_IN; j++)
            for (int d = 0; d < n->D; d++) {
                float sp = n->hi[d] - n->lo[d];
                xin[j][d] = n->lo[d] - 0.1f * sp + 1.2f * sp * ((float)(xorshift32() >> 8) / 16777216.0f);
            }
        double t;
        BATCHED(n->policy_from_obs(xin[i]), t);
        printf("klasik,%s,%s,%d,%d,%.1f\r\n", n->task, n->net_id, n->bits, n->macs, t);
    }
    printf("CSV_BITTI\r\nKLASIK BITTI\r\n");
    return 0;
}
