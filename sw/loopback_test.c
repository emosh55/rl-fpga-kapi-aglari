/* D6: PS <-> PL communication floor through the AXI-Lite loopback IPs (H4 calibration).
 *   lb_w2 (W = 2) at 0x43C0_0000, lb_w3 (W = 3) at 0x43C1_0000  (hw/d6_loopback.tcl)
 * Register map: contract/README.md section 7. Timing rule: section 8 (every timed
 * interval ends with a read). Build -O2, run from Vitis with the arty_lb platform.
 *
 * 1. Correctness: 10000 rounds of random words per IP: read back, valid stays 0 until
 *    the last word, output = valid | word0[1:0], PL cycle counter = 1.
 * 2. Single-op timing: 10000 x (write W words, read 0x10 until valid), each timed with
 *    the global timer (overhead 13 ticks = 40 ns, docs/zamanlayici_yuku.md).
 * 3. Batched timing: 100 batches of 100 ops, timer overhead spread over 100 ops.
 *    Same for a bare read of 0x10, which gives the cost of one AXI read.
 * 4. CSV of every single-op sample, between CSV_BASLA and CSV_BITTI lines. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "xparameters.h"

#ifndef XPAR_CPU_CORE_CLOCK_FREQ_HZ
#define XPAR_CPU_CORE_CLOCK_FREQ_HZ XPAR_CPU_CORTEXA9_CORE_CLOCK_FREQ_HZ
#endif

#define LB2_BASE 0x43C00000u
#define LB3_BASE 0x43C10000u
#define REG(b, off) (*(volatile uint32_t *)(uintptr_t)((b) + (off)))
#define OUT_OFF  0x10u
#define CNT_OFF  0x14u
#define VALID    0x80000000u

#define N_CHECK  10000
#define N_TIME   10000
#define N_BATCH  100
#define BATCH    100
#define POLL_MAX 1000

#define GT_LO   (*(volatile uint32_t *)0xF8F00200u)
#define GT_HI   (*(volatile uint32_t *)0xF8F00204u)
#define GT_CTRL (*(volatile uint32_t *)0xF8F00208u)

static uint32_t dt[N_TIME];
static uint16_t polls[N_TIME];
static uint32_t srt[N_TIME];
static uint32_t words[N_TIME][3];

static inline uint64_t gt_read(void)
{
    uint32_t hi, lo, hi2;
    do { hi = GT_HI; lo = GT_LO; hi2 = GT_HI; } while (hi != hi2);
    return ((uint64_t)hi << 32) | lo;
}

static inline uint32_t rd_ttbr0(void) { uint32_t v; __asm__ volatile("mrc p15, 0, %0, c2, c0, 0" : "=r"(v)); return v; }

static uint32_t rng = 0x2545F491u;
static inline uint32_t xorshift32(void)
{
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return rng;
}

static int cmp_u32(const void *a, const void *b)
{
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    return (x > y) - (x < y);
}

static double ns_per_tick;

/* One decision's worth of traffic: write W words, read until valid. Returns the read count. */
static inline uint32_t op(uint32_t base, int W, const uint32_t *w)
{
    for (int k = 0; k < W; k++) REG(base, 4u * (uint32_t)k) = w[k];
    uint32_t n = 0, o;
    do { o = REG(base, OUT_OFF); n++; } while (!(o & VALID) && n < POLL_MAX);
    return n;
}

static int check(uint32_t base, int W)
{
    unsigned e_rb = 0, e_early = 0, e_out = 0, e_cnt = 0, e_poll = 0, maxpoll = 0;
    for (int i = 0; i < N_CHECK; i++) {
        uint32_t w[3];
        for (int k = 0; k < W; k++) {
            w[k] = xorshift32();
            REG(base, 4u * (uint32_t)k) = w[k];
            if (k < W - 1 && (REG(base, OUT_OFF) & VALID)) e_early++;
        }
        uint32_t n = 0, o;
        do { o = REG(base, OUT_OFF); n++; } while (!(o & VALID) && n < POLL_MAX);
        if (n >= POLL_MAX) e_poll++;
        if (n > maxpoll) maxpoll = n;
        if (o != (VALID | (w[0] & 3u))) e_out++;
        if (REG(base, CNT_OFF) != 1u) e_cnt++;
        for (int k = 0; k < W; k++) if (REG(base, 4u * (uint32_t)k) != w[k]) e_rb++;
    }
    int bad = e_rb + e_early + e_out + e_cnt + e_poll;
    printf("W=%d dogruluk, %d tur: geri okuma hatasi=%u erken gecerli=%u cikis hatasi=%u "
           "sayac hatasi=%u zaman asimi=%u en cok okuma=%u -> %s\r\n",
           W, N_CHECK, e_rb, e_early, e_out, e_cnt, e_poll, maxpoll, bad ? "KALDI" : "GECTI");
    return bad;
}

static void stats(const char *name, const uint32_t *v, int n)
{
    for (int i = 0; i < n; i++) srt[i] = v[i];
    qsort(srt, (size_t)n, sizeof srt[0], cmp_u32);
    uint32_t mn = srt[0], med = srt[n / 2], p99 = srt[(n * 99) / 100], mx = srt[n - 1];
    printf("%s ticks: min=%lu med=%lu p99=%lu max=%lu | ns: min=%.1f med=%.1f p99=%.1f max=%.1f\r\n",
           name, (unsigned long)mn, (unsigned long)med, (unsigned long)p99, (unsigned long)mx,
           mn * ns_per_tick, med * ns_per_tick, p99 * ns_per_tick, mx * ns_per_tick);
}

static void timing(uint32_t base, int W)
{
    for (int i = 0; i < N_TIME; i++)
        for (int k = 0; k < W; k++) words[i][k] = xorshift32();
    for (int i = 0; i < 1000; i++) op(base, W, words[i]);          /* warm up */

    unsigned maxp = 0, multi = 0;
    for (int i = 0; i < N_TIME; i++) {
        uint64_t t0 = gt_read();
        uint32_t n = op(base, W, words[i]);
        uint64_t t1 = gt_read();
        dt[i] = (uint32_t)(t1 - t0);
        polls[i] = (uint16_t)n;
        if (n > maxp) maxp = n;
        if (n > 1) multi++;
    }
    char name[48];
    snprintf(name, sizeof name, "W=%d tek islem (zamanlayici yuku dahil)", W);
    stats(name, dt, N_TIME);
    printf("W=%d okuma sayisi: en cok=%u, 1'den fazla okunan islem=%u\r\n", W, maxp, multi);

    static uint32_t bt[N_BATCH];
    for (int b = 0; b < N_BATCH; b++) {
        uint64_t t0 = gt_read();
        for (int j = 0; j < BATCH; j++) op(base, W, words[(b * BATCH + j) % N_TIME]);
        uint64_t t1 = gt_read();
        bt[b] = (uint32_t)(t1 - t0);
    }
    snprintf(name, sizeof name, "W=%d %d'luk grup", W, BATCH);
    stats(name, bt, N_BATCH);
    printf("W=%d grup medyani / %d = %.1f ns bir islem\r\n", W, BATCH, srt[N_BATCH / 2] * ns_per_tick / BATCH);
}

static void read_cost(uint32_t base)
{
    static uint32_t bt[N_BATCH];
    volatile uint32_t sink;
    for (int b = 0; b < N_BATCH; b++) {
        uint64_t t0 = gt_read();
        for (int j = 0; j < BATCH; j++) sink = REG(base, OUT_OFF);
        uint64_t t1 = gt_read();
        bt[b] = (uint32_t)(t1 - t0);
    }
    (void)sink;
    stats("Tek okuma, 100'luk grup", bt, N_BATCH);
    printf("Bir AXI okumasi = %.1f ns (grup medyani / %d)\r\n", srt[N_BATCH / 2] * ns_per_tick / BATCH, BATCH);
}

static void csv(int W)
{
    printf("CSV_BASLA W=%d\r\nW,i,ticks,ns,polls\r\n", W);
    for (int i = 0; i < N_TIME; i++)
        printf("%d,%d,%lu,%.1f,%u\r\n", W, i, (unsigned long)dt[i], dt[i] * ns_per_tick, (unsigned)polls[i]);
    printf("CSV_BITTI W=%d\r\n", W);
}

int main(void)
{
    printf("\r\nD6 loopback_test\r\n");
    uint32_t ctrl = GT_CTRL;
    if (!(ctrl & 1u)) { GT_CTRL = ctrl | 1u; printf("global timer was off, enabled it\r\n"); }
    double cps = (double)XPAR_CPU_CORE_CLOCK_FREQ_HZ / 2.0 / (double)(((GT_CTRL >> 8) & 0xFFu) + 1u);
    ns_per_tick = 1e9 / cps;
    const volatile uint32_t *tt = (const volatile uint32_t *)(uintptr_t)(rd_ttbr0() & ~0x3FFFu);
    printf("CPU=%lu Hz  %.3f ns/tick  MMU descriptor 0x43C00000=0x%08lx\r\n",
           (unsigned long)XPAR_CPU_CORE_CLOCK_FREQ_HZ, ns_per_tick, (unsigned long)tt[0x43C]);

    /* If the FPGA is not programmed this first read never returns: stop the run, nothing is harmed. */
    printf("lb_w2 0x10=0x%08lx  lb_w3 0x10=0x%08lx\r\n",
           (unsigned long)REG(LB2_BASE, OUT_OFF), (unsigned long)REG(LB3_BASE, OUT_OFF));

    int bad = check(LB2_BASE, 2) + check(LB3_BASE, 3);
    if (bad) { printf("DOGRULUK KALDI: sureler olculmedi. Ciktiyi inceleyin.\r\n"); return 1; }

    read_cost(LB2_BASE);
    timing(LB2_BASE, 2);
    csv(2);
    timing(LB3_BASE, 3);
    csv(3);
    printf("D6 BITTI\r\n");
    return 0;
}
