/* M3: LunarLander kapi aglari kartta (W=4, 4 eylem, D=8). Platform: arty_ll (hw/m3_lunar.tcl, bitstream'li).
 * Tablo: gen/out/m3/m3_table.h (gen/gen_m3.py). base != 0 -> FPGA IP'si; base == 0 -> yalnizca ARM'da surelenir.
 * Kayit haritasi: sozlesme madde 7 + 0x18 = puan0 | puan1<<16, 0x1C = puan2 | puan3<<16. -O2, -ffast-math YOK.
 * Tahmin bu programdan once yazildi: docs/m3_tahmin.md.
 * 1. Dogruluk (once, hepsi gecmeden sure olculmez):
 *    IP: 200 altin vektor (eylem, 4 puan, sayac = 4, ARM eylemi), 10000 rastgele gozlemde FPGA = ARM,
 *        100000 zorlayici gozlemde sayim termometresi = sozlesme termometresi.
 *    Yalnizca ARM: 200 altin vektor, ayni termometre esitligi, 10000 gozlemde ARM(sayim) = policy_from_obs.
 * 2. Sure (100'luk grup medyani / 100): termometre (eski / tamsayi / sayim, D=8);
 *    her IP icin FPGA ag, ARM ag, FPGA karar ve ARM karar (eski ve sayim termometresiyle);
 *    yalnizca ARM aglari icin ARM ag ve ARM karar (sayim), FPGA karar suresine orani. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "xparameters.h"
#include "thermo.h"
#include "thermo_count.h"
#include "m3_table.h"

#ifndef XPAR_CPU_CORE_CLOCK_FREQ_HZ
#define XPAR_CPU_CORE_CLOCK_FREQ_HZ XPAR_CPU_CORTEXA9_CORE_CLOCK_FREQ_HZ
#endif
#define REG(b, off) (*(volatile uint32_t *)(uintptr_t)((b) + (off)))
#define OUT_OFF 0x10u
#define CNT_OFF 0x14u
#define S01_OFF 0x18u
#define S23_OFF 0x1Cu
#define VALID   0x80000000u
#define POLL_MAX 1000
#define GT_LO   (*(volatile uint32_t *)0xF8F00200u)
#define GT_HI   (*(volatile uint32_t *)0xF8F00204u)
#define GT_CTRL (*(volatile uint32_t *)0xF8F00208u)

#define N_IN    1024
#define N_BATCH 100
#define BATCH   100
#define N_RAND  10000
#define N_EDGE  100000

static double ns_per_tick;
static uint32_t bt[N_BATCH];
static uint32_t win[N_IN][4];
static float xin[N_IN][8];
static uint32_t keys[M3_N][128];
static uint32_t wtmp[4];
static volatile int sink;
static unsigned maxpoll;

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
/* Zorlayici gozlem: tam esik, esige komsu float, +-0, +-sonsuz ya da esik araliginin %10 disina tasan rastgele. */
static void edge_obs(const float *T, int D, float *x)
{
    for (int d = 0; d < D; d++) {
        uint32_t r = xorshift32();
        const float *t = T + 16 * d;
        switch (r & 7u) {
        case 0: x[d] = t[(r >> 8) & 15u]; break;
        case 1: { uint32_t bb; memcpy(&bb, &t[(r >> 8) & 15u], 4);   /* komsu float (libm gerekmesin) */
                  bb += (r & 0x10000u) ? 1u : 0xFFFFFFFFu; memcpy(&x[d], &bb, 4); } break;
        case 2: x[d] = (r & 0x10000u) ? 0.0f : -0.0f; break;
        case 3: x[d] = (r & 0x10000u) ? INFINITY : -INFINITY; break;
        default: { float lo = t[0], sp = t[15] - t[0];
                   x[d] = lo - 0.1f * sp + 1.2f * sp * ((float)(xorshift32() >> 8) / 16777216.0f); }
        }
    }
}

/* Bir FPGA karari: W kelime yaz, gecerli olana kadar 0x10'u oku. Eylemi dondurur (gecerli gelmezse +0x100). */
static inline int fpga_op(uint32_t base, int W, const uint32_t *w)
{
    for (int k = 0; k < W; k++) REG(base, 4u * (uint32_t)k) = w[k];
    uint32_t n = 0, o;
    do { o = REG(base, OUT_OFF); n++; } while (!(o & VALID) && n < POLL_MAX);
    if (n > maxpoll) maxpoll = n;
    return (int)(o & 3u) | ((o & VALID) ? 0 : 0x100);
}
static inline int fpga_decide_old(int k, const float *x)
{
    const m3_net_t *n = &m3_nets[k];
    uint32_t w[4];
    thermo_encode(x, n->D, 16, n->thresholds, w);
    return fpga_op(n->base, n->W, w);
}
static inline int fpga_decide_count(int k, const float *x)
{
    const m3_net_t *n = &m3_nets[k];
    uint32_t w[4];
    thermo_encode_count(x, n->D, keys[k], w);
    return fpga_op(n->base, n->W, w);
}
static inline int arm_decide_count(int k, const float *x)
{
    const m3_net_t *n = &m3_nets[k];
    uint32_t w[4];
    thermo_encode_count(x, n->D, keys[k], w);
    return n->policy(w);
}

static int check(int k)
{
    const m3_net_t *n = &m3_nets[k];
    int e_act = 0, e_s = 0, e_cnt = 0, e_arm = 0, e_rand = 0, e_bits = 0, e_cdec = 0;
    float x[8];
    uint32_t a[4], b[4];
    for (int i = 0; i < n->n_gold; i++) {
        e_arm += n->policy(n->gin[i]) != n->ga[i];
        if (!n->base) continue;
        int act = fpga_op(n->base, n->W, n->gin[i]);
        uint32_t s01 = REG(n->base, S01_OFF), s23 = REG(n->base, S23_OFF), c = REG(n->base, CNT_OFF);
        e_act += act != n->ga[i];
        e_s += (int)(s01 & 0xFFFFu) != n->gs[i][0] || (int)(s01 >> 16) != n->gs[i][1] ||
               (int)(s23 & 0xFFFFu) != n->gs[i][2] || (int)(s23 >> 16) != n->gs[i][3];
        e_cnt += c != 4u;
    }
    for (int i = 0; i < N_EDGE; i++) {
        edge_obs(n->thresholds, n->D, x);
        thermo_encode(x, n->D, 16, n->thresholds, a);
        thermo_encode_count(x, n->D, keys[k], b);
        for (int w = 0; w < n->W; w++) e_bits += a[w] != b[w];
    }
    for (int i = 0; i < N_RAND; i++) {
        rand_obs(n->thresholds, n->D, x);
        int want = n->policy_from_obs(x);
        if (n->base) { e_rand += fpga_decide_old(k, x) != want; e_cdec += fpga_decide_count(k, x) != want; }
        else e_cdec += arm_decide_count(k, x) != want;
    }
    int bad = e_act + e_s + e_cnt + e_arm + e_rand + e_bits + e_cdec;
    if (n->base)
        printf("%s %s (%d kapi) @0x%08lx: altin %d -> eylem %d, puan %d, sayac %d, ARM %d hata; "
               "rastgele %d: FPGA!=ARM %d, FPGA(sayim)!=ARM %d; termometre %d gozlem: sayim!=sozlesme %d -> %s\r\n",
               n->task, n->net_id, n->gates, (unsigned long)n->base, n->n_gold, e_act, e_s, e_cnt, e_arm, N_RAND,
               e_rand, e_cdec, N_EDGE, e_bits, bad ? "KALDI" : "GECTI");
    else
        printf("%s %s (%d kapi, yalnizca ARM): altin %d -> ARM %d hata; rastgele %d: ARM(sayim)!=policy_from_obs %d; "
               "termometre %d gozlem: sayim!=sozlesme %d -> %s\r\n", n->task, n->net_id, n->gates, n->n_gold, e_arm,
               N_RAND, e_cdec, N_EDGE, e_bits, bad ? "KALDI" : "GECTI");
    return bad;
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
    printf("\r\ngatenet_m3 (M3: LunarLander kapi aglari, W=4)\r\n");
    uint32_t ctrl = GT_CTRL;
    if (!(ctrl & 1u)) { GT_CTRL = ctrl | 1u; printf("global timer kapaliydi, acildi\r\n"); }
    ns_per_tick = 1e9 / ((double)XPAR_CPU_CORE_CLOCK_FREQ_HZ / 2.0 / (double)(((GT_CTRL >> 8) & 0xFFu) + 1u));
#if defined(__OPTIMIZE__)
    printf("derleyici iyilestirmesi acik (__OPTIMIZE__); seviye UserConfig'de\r\n");
#else
    printf("UYARI: -O0 ile derlenmis, sureler gecersiz. UserConfig'de -O2 secin.\r\n");
#endif

    /* FPGA programli degilse bu okuma hic donmez: Run'i durdurun, bir sey bozulmaz. */
    for (int k = 0; k < M3_N; k++)
        if (m3_nets[k].base)
            printf("%s 0x10=0x%08lx\r\n", m3_nets[k].net_id, (unsigned long)REG(m3_nets[k].base, OUT_OFF));

    for (int k = 0; k < M3_N; k++) {
        const float *T = m3_nets[k].thresholds;
        int D = m3_nets[k].D;
        for (int j = 1; j < 16 * D; j++)
            if (j % 16 && T[j] < T[j - 1]) { printf("ESIKLER SIRALI DEGIL (%s): sayim termometresi kullanilamaz\r\n",
                                                      m3_nets[k].net_id); return 1; }
        thermo_fast_keys(T, 16 * D, keys[k]);
    }
    int bad = 0;
    for (int k = 0; k < M3_N; k++) bad += check(k);
    if (bad) { printf("DOGRULUK KALDI: sureler olculmedi. Ciktiyi inceleyin.\r\n"); return 1; }

    printf("CSV_BASLA\r\ntermo,task,D,eski_ns,tamsayi_ns,sayim_ns\r\n");
    {
        const m3_net_t *n = &m3_nets[0];
        for (int j = 0; j < N_IN; j++) rand_obs(n->thresholds, n->D, xin[j]);
        double t_old, t_int, t_cnt;
        BATCHED((thermo_encode(xin[i], n->D, 16, n->thresholds, wtmp), (int)wtmp[0]), t_old);
        BATCHED((thermo_encode_fast(xin[i], n->D, 16, keys[0], wtmp), (int)wtmp[0]), t_int);
        BATCHED((thermo_encode_count(xin[i], n->D, keys[0], wtmp), (int)wtmp[0]), t_cnt);
        printf("termo,%s,%d,%.1f,%.1f,%.1f\r\n", n->task, n->D, t_old, t_int, t_cnt);
    }
    double f_dec_ref = 0;
    printf("ip,task,net_id,kapi,W,fpga_net_ns,arm_net_ns,fpga_karar_eski_ns,arm_karar_eski_ns,"
           "fpga_karar_sayim_ns,arm_karar_sayim_ns,en_cok_okuma\r\n");
    for (int k = 0; k < M3_N; k++) {
        const m3_net_t *n = &m3_nets[k];
        if (!n->base) continue;
        for (int j = 0; j < N_IN; j++) {
            rand_obs(n->thresholds, n->D, xin[j]);
            thermo_encode(xin[j], n->D, 16, n->thresholds, win[j]);
        }
        double f_net, a_net, f_old, a_old, f_cnt, a_cnt;
        maxpoll = 0;
        BATCHED(fpga_op(n->base, n->W, win[i]), f_net);
        BATCHED(n->policy(win[i]), a_net);
        BATCHED(fpga_decide_old(k, xin[i]), f_old);
        BATCHED(n->policy_from_obs(xin[i]), a_old);
        BATCHED(fpga_decide_count(k, xin[i]), f_cnt);
        BATCHED(arm_decide_count(k, xin[i]), a_cnt);
        if (f_dec_ref == 0) f_dec_ref = f_cnt;
        printf("ip,%s,%s,%d,%d,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%u\r\n", n->task, n->net_id, n->gates, n->W, f_net, a_net,
               f_old, a_old, f_cnt, a_cnt, maxpoll);
    }
    printf("arm,task,net_id,kapi,arm_net_ns,arm_karar_sayim_ns,fpga_karar_sayim_ns,fpga_bolu_arm\r\n");
    for (int k = 0; k < M3_N; k++) {
        const m3_net_t *n = &m3_nets[k];
        if (n->base) continue;
        for (int j = 0; j < N_IN; j++) {
            rand_obs(n->thresholds, n->D, xin[j]);
            thermo_encode(xin[j], n->D, 16, n->thresholds, win[j]);
        }
        double a_net, a_cnt;
        BATCHED(n->policy(win[i]), a_net);
        BATCHED(arm_decide_count(k, xin[i]), a_cnt);
        printf("arm,%s,%s,%d,%.1f,%.1f,%.1f,%.2f\r\n", n->task, n->net_id, n->gates, a_net, a_cnt, f_dec_ref,
               f_dec_ref / a_cnt);
    }
    printf("CSV_BITTI\r\nM3 BITTI\r\n");
    return 0;
}
