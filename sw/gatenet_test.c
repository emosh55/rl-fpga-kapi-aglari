/* M2: kapi agi IP'leri kartta. Ayni ag hem FPGA'da (gen/gen_vhdl.py) hem ARM'de C (gen/gen_c.py) calisir.
 * Platform: arty_gn (hw/m2_gatenet.tcl, bitstream'li). Adresler gen/out/m2/m2_table.h'de.
 * Kayit haritasi: sozlesme madde 7 + 0x18/0x1C puanlar. Derleme -O2, -ffast-math YOK.
 * 1. Dogruluk: her IP icin 200 altin vektor (eylem, puanlar, PL sayaci = 4) + 10000 rastgele gozlemde FPGA = ARM.
 * 2. Sure (100'luk grup medyani / 100): FPGA ag (W yaz + gecerli oku), ARM ag (policy),
 *    FPGA karar (termometre + W yaz + oku), ARM karar (policy_from_obs). */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "xparameters.h"
#include "thermo.h"
#include "m2_table.h"

#ifndef XPAR_CPU_CORE_CLOCK_FREQ_HZ
#define XPAR_CPU_CORE_CLOCK_FREQ_HZ XPAR_CPU_CORTEXA9_CORE_CLOCK_FREQ_HZ
#endif
#define REG(b, off) (*(volatile uint32_t *)(uintptr_t)((b) + (off)))
#define OUT_OFF 0x10u
#define CNT_OFF 0x14u
#define S01_OFF 0x18u
#define S2_OFF  0x1Cu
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
static uint32_t bt[N_BATCH];
static uint32_t win[N_IN][3];
static float xin[N_IN][6];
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

/* Bir FPGA karari: W kelime yaz, gecerli olana kadar 0x10'u oku. Eylemi dondurur. */
static inline int fpga_op(uint32_t base, int W, const uint32_t *w)
{
    for (int k = 0; k < W; k++) REG(base, 4u * (uint32_t)k) = w[k];
    uint32_t n = 0, o;
    do { o = REG(base, OUT_OFF); n++; } while (!(o & VALID) && n < POLL_MAX);
    if (n > maxpoll) maxpoll = n;
    return (int)(o & 3u) | ((o & VALID) ? 0 : 0x100);
}
static inline int fpga_decide(const m2_net_t *n, const float *x)
{
    uint32_t w[3];
    thermo_encode(x, n->D, 16, n->thresholds, w);
    return fpga_op(n->base, n->W, w);
}

static int check(const m2_net_t *n)
{
    int e_act = 0, e_s = 0, e_cnt = 0, e_arm = 0, e_rand = 0;
    for (int i = 0; i < n->n_gold; i++) {
        int a = fpga_op(n->base, n->W, n->gin[i]);
        uint32_t s01 = REG(n->base, S01_OFF), s2 = REG(n->base, S2_OFF), c = REG(n->base, CNT_OFF);
        e_act += a != n->ga[i];
        e_s += (int)(s01 & 0xFFFFu) != n->gs[i][0] || (int)(s01 >> 16) != n->gs[i][1] ||
               (n->A > 2 && (int)(s2 & 0xFFFFu) != n->gs[i][2]);
        e_cnt += c != 4u;
        e_arm += n->policy(n->gin[i]) != n->ga[i];
    }
    float x[6];
    for (int i = 0; i < N_RAND; i++) {
        rand_obs(n->thresholds, n->D, x);
        e_rand += fpga_decide(n, x) != n->policy_from_obs(x);
    }
    int bad = e_act + e_s + e_cnt + e_arm + e_rand;
    printf("%s %s @0x%08lx: altin %d vektor -> eylem hata %d, puan hata %d, sayac hata %d, ARM hata %d; "
           "rastgele %d gozlem FPGA!=ARM %d -> %s\r\n", n->task, n->net_id, (unsigned long)n->base, n->n_gold,
           e_act, e_s, e_cnt, e_arm, N_RAND, e_rand, bad ? "KALDI" : "GECTI");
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
    printf("\r\ngatenet_test (M2: kapi agi FPGA'da ve ARM'de)\r\n");
    uint32_t ctrl = GT_CTRL;
    if (!(ctrl & 1u)) { GT_CTRL = ctrl | 1u; printf("global timer kapaliydi, acildi\r\n"); }
    ns_per_tick = 1e9 / ((double)XPAR_CPU_CORE_CLOCK_FREQ_HZ / 2.0 / (double)(((GT_CTRL >> 8) & 0xFFu) + 1u));

    /* FPGA programli degilse bu okuma hic donmez: Run'i durdurun, bir sey bozulmaz. */
    for (int i = 0; i < M2_N; i++)
        printf("%s 0x10=0x%08lx\r\n", m2_nets[i].net_id, (unsigned long)REG(m2_nets[i].base, OUT_OFF));

    int bad = 0;
    for (int i = 0; i < M2_N; i++) bad += check(&m2_nets[i]);
    if (bad) { printf("DOGRULUK KALDI: sureler olculmedi. Ciktiyi inceleyin.\r\n"); return 1; }

    printf("CSV_BASLA\r\ntask,net_id,W,fpga_net_ns,arm_net_ns,fpga_karar_ns,arm_karar_ns,en_cok_okuma\r\n");
    for (int k = 0; k < M2_N; k++) {
        const m2_net_t *n = &m2_nets[k];
        for (int j = 0; j < N_IN; j++) {
            rand_obs(n->thresholds, n->D, xin[j]);
            thermo_encode(xin[j], n->D, 16, n->thresholds, win[j]);
        }
        double f_net, a_net, f_dec, a_dec;
        maxpoll = 0;
        BATCHED(fpga_op(n->base, n->W, win[i]), f_net);
        BATCHED(n->policy(win[i]), a_net);
        BATCHED(fpga_decide(n, xin[i]), f_dec);
        BATCHED(n->policy_from_obs(xin[i]), a_dec);
        printf("%s,%s,%d,%.1f,%.1f,%.1f,%.1f,%u\r\n", n->task, n->net_id, n->W, f_net, a_net, f_dec, a_dec, maxpoll);
    }
    printf("CSV_BITTI\r\nM2 BITTI\r\n");
    return 0;
}
