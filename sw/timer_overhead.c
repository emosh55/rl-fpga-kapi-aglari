/* D4: cost of one global-timer read on the Arty Z7-10 (bare metal),
 * plus the cache / MMU / core state actually in effect at run time (for D5).
 * 10000 back-to-back pairs; prints min / median / p99 / max in ticks and ns.
 *
 * The 2024.1 SDT BSP does not export xtime_l.h, so the Cortex-A9 global timer
 * (base 0xF8F00200) is read directly, the same way XTime_GetTime() does it:
 * high, low, high again, retry if the high word changed.
 * Tick rate = PERIPHCLK / (prescaler + 1), PERIPHCLK = CPU clock / 2. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "xparameters.h"

#ifndef XPAR_CPU_CORE_CLOCK_FREQ_HZ
#define XPAR_CPU_CORE_CLOCK_FREQ_HZ XPAR_CPU_CORTEXA9_CORE_CLOCK_FREQ_HZ
#endif

#define N 10000
static uint32_t d[N];

#define GT_LO    (*(volatile uint32_t *)0xF8F00200u)
#define GT_HI    (*(volatile uint32_t *)0xF8F00204u)
#define GT_CTRL  (*(volatile uint32_t *)0xF8F00208u)   /* bit0 enable, bits 15:8 prescaler */
#define L2C_CTRL (*(volatile uint32_t *)0xF8F02100u)   /* PL310 control, bit0 = L2 on */

static inline uint64_t gt_read(void)
{
    uint32_t hi, lo, hi2;
    do { hi = GT_HI; lo = GT_LO; hi2 = GT_HI; } while (hi != hi2);
    return ((uint64_t)hi << 32) | lo;
}

static inline uint32_t rd_sctlr(void) { uint32_t v; __asm__ volatile("mrc p15, 0, %0, c1, c0, 0" : "=r"(v)); return v; }
static inline uint32_t rd_ttbr0(void) { uint32_t v; __asm__ volatile("mrc p15, 0, %0, c2, c0, 0" : "=r"(v)); return v; }
static inline uint32_t rd_mpidr(void) { uint32_t v; __asm__ volatile("mrc p15, 0, %0, c0, c0, 5" : "=r"(v)); return v; }

static int cmp_u32(const void *a, const void *b)
{
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    return (x > y) - (x < y);
}

int main(void)
{
    uint32_t sctlr = rd_sctlr();
    const volatile uint32_t *tt = (const volatile uint32_t *)(uintptr_t)(rd_ttbr0() & ~0x3FFFu);
    printf("\r\nD5 run-time state\r\n");
    printf("core=%lu  MMU=%lu D-cache=%lu I-cache=%lu branch-pred=%lu  L2=%lu\r\n",
           (unsigned long)(rd_mpidr() & 3u), (unsigned long)(sctlr & 1u),
           (unsigned long)((sctlr >> 2) & 1u), (unsigned long)((sctlr >> 12) & 1u),
           (unsigned long)((sctlr >> 11) & 1u), (unsigned long)(L2C_CTRL & 1u));
    printf("MMU descriptors: 0x00100000=0x%08lx  0x40000000=0x%08lx  0x80000000=0x%08lx\r\n",
           (unsigned long)tt[0x001], (unsigned long)tt[0x400], (unsigned long)tt[0x800]);

    uint32_t ctrl = GT_CTRL;
    printf("global timer ctrl=0x%08lx (enable=%lu prescaler=%lu)\r\n",
           (unsigned long)ctrl, (unsigned long)(ctrl & 1u), (unsigned long)((ctrl >> 8) & 0xFFu));
    if (!(ctrl & 1u)) { GT_CTRL = ctrl | 1u; printf("global timer was off, enabled it\r\n"); }

    uint64_t t0, t1;
    for (int i = 0; i < 1000; i++) t0 = gt_read();      /* warm up caches */
    (void)t0;

    for (int i = 0; i < N; i++) {
        t0 = gt_read();
        t1 = gt_read();
        d[i] = (uint32_t)(t1 - t0);
    }
    qsort(d, N, sizeof d[0], cmp_u32);

    double cps = (double)XPAR_CPU_CORE_CLOCK_FREQ_HZ / 2.0 / (double)(((GT_CTRL >> 8) & 0xFFu) + 1u);
    double ns = 1e9 / cps;
    uint32_t mn = d[0], med = d[N / 2], p99 = d[(N * 99) / 100], mx = d[N - 1];
    printf("\r\nD4 timer overhead, N=%d pairs\r\n", N);
    printf("CPU=%lu Hz  counts_per_second=%.0f (%.3f ns/tick)\r\n",
           (unsigned long)XPAR_CPU_CORE_CLOCK_FREQ_HZ, cps, ns);
    printf("ticks: min=%lu med=%lu p99=%lu max=%lu\r\n",
           (unsigned long)mn, (unsigned long)med, (unsigned long)p99, (unsigned long)mx);
    printf("ns:    min=%.1f med=%.1f p99=%.1f max=%.1f\r\n", mn * ns, med * ns, p99 * ns, mx * ns);
    return 0;
}
