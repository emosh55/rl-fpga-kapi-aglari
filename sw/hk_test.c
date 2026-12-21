/* H3 kart: hls4ml klasik ag IP'leri (hw/h3_hk.tcl, kabuk gen/gen_hk.py). Platform: arty_hk (bitstream'li). -O2.
 * Tablo gen/out/hk/hk_table.h. ARM kodu gen/out/klasik (skaler, kartta dogrulanmis) ve gen/out/neon (NEON, ayri
 * dosyalar, kendi #pragma GCC target("fpu=neon") satirlariyla).
 * Kayit haritasi: 0x00/0x04 nicemli giris (int8, kelime k bayt j = q_(4k+j)), son kelime baslatir; 0x10 bit 31 gecerli,
 * 1:0 eylem; 0x14 PL cevrim sayaci; 0x18-0x24 puan 0..3 (ham ap_fixed<32,16>).
 * Tahmin bu programdan once yazildi: docs/hk_tahmin.md.
 * 1. Dogruluk (once; hepsi gecmeden sure olculmez):
 *    her IP: 200 altin gozlem (ARM paketleme = Python kelimeleri, FPGA eylem + puanlar, ARM eylemi, NEON eylemi);
 *            10000 rastgele gozlem: FPGA karari = ARM karari (ve NEON = skaler).
 *    yalnizca ARM aglari (float dogrusal): 10000 rastgele gozlemde NEON = skaler.
 * 2. Sure (100'luk grup medyani / 100): paketleme, FPGA ag (hazir kelimeler), FPGA karar (paketleme dahil),
 *    ARM karar (skaler; varsa NEON). */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "xparameters.h"
#include "hk_table.h"

#ifndef XPAR_CPU_CORE_CLOCK_FREQ_HZ
#define XPAR_CPU_CORE_CLOCK_FREQ_HZ XPAR_CPU_CORTEXA9_CORE_CLOCK_FREQ_HZ
#endif
#define REG(b, off) (*(volatile uint32_t *)(uintptr_t)((b) + (off)))
#define OUT_OFF 0x10u
#define CNT_OFF 0x14u
#define S0_OFF  0x18u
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
static uint32_t win[N_IN][2];
static float xin[N_IN][8];
static uint32_t wtmp[2];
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
/* esik araliginin %10 disina tasan rastgele gozlem (nicemlemenin doyma kollarini da calistirir) */
static void rand_obs(const float *lo, const float *hi, int D, float *x)
{
    for (int d = 0; d < D; d++) {
        float sp = hi[d] - lo[d];
        x[d] = lo[d] - 0.1f * sp + 1.2f * sp * ((float)(xorshift32() >> 8) / 16777216.0f);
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
static inline int fpga_decide(const hk_ip_t *n, const float *x)
{
    uint32_t w[2];
    n->pack(x, w);
    return fpga_op(n->base, n->W, w);
}

static int check(const hk_ip_t *n)
{
    int e_pack = 0, e_act = 0, e_s = 0, e_arm = 0, e_neon = 0, e_rand = 0, e_rneon = 0;
    uint32_t cmin = 0xFFFFFFFFu, cmax = 0, w[2];
    float x[8];
    for (int i = 0; i < HK_GOLD; i++) {
        n->pack(n->gx[i], w);
        for (int k = 0; k < n->W; k++) e_pack += w[k] != n->gw[i][k];
        e_arm += n->policy_from_obs(n->gx[i]) != n->ga[i];
        if (n->policy_neon) e_neon += n->policy_neon(n->gx[i]) != n->ga[i];
        int act = fpga_op(n->base, n->W, n->gw[i]);
        e_act += act != n->ga[i];
        int bs = 0;
        for (int a = 0; a < n->A; a++) bs |= (int32_t)REG(n->base, S0_OFF + 4u * (uint32_t)a) != n->gs[i][a];
        e_s += bs;
        uint32_t c = REG(n->base, CNT_OFF);
        if (c < cmin) cmin = c;
        if (c > cmax) cmax = c;
    }
    for (int i = 0; i < N_RAND; i++) {
        rand_obs(n->lo, n->hi, n->D, x);
        int want = n->policy_from_obs(x);
        e_rand += fpga_decide(n, x) != want;
        if (n->policy_neon) e_rneon += n->policy_neon(x) != want;
    }
    int bad = e_pack + e_act + e_s + e_arm + e_neon + e_rand + e_rneon;
    printf("%s %s @0x%08lx (W=%d, %d MAC): altin %d -> paketleme %d, eylem %d, puan %d, ARM %d, NEON %d hata, "
           "sayac %lu-%lu; rastgele %d: FPGA!=ARM %d, NEON!=ARM %d -> %s\r\n",
           n->task, n->tag, (unsigned long)n->base, n->W, n->macs, HK_GOLD, e_pack, e_act, e_s, e_arm,
           n->policy_neon ? e_neon : -1, (unsigned long)cmin, (unsigned long)cmax, N_RAND, e_rand,
           n->policy_neon ? e_rneon : -1, bad ? "KALDI" : "GECTI");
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
    printf("\r\nhk_test (H3: hls4ml klasik ag IP'leri)\r\n");
    uint32_t ctrl = GT_CTRL;
    if (!(ctrl & 1u)) { GT_CTRL = ctrl | 1u; printf("global timer kapaliydi, acildi\r\n"); }
    ns_per_tick = 1e9 / ((double)XPAR_CPU_CORE_CLOCK_FREQ_HZ / 2.0 / (double)(((GT_CTRL >> 8) & 0xFFu) + 1u));
#if defined(__OPTIMIZE__)
    printf("derleyici iyilestirmesi acik (__OPTIMIZE__); seviye UserConfig'de\r\n");
#else
    printf("UYARI: -O0 ile derlenmis, sureler gecersiz. UserConfig'de -O2 secin.\r\n");
#endif
    /* FPGA programli degilse bu okuma hic donmez: Run'i durdurun, bir sey bozulmaz. */
    for (int k = 0; k < HK_N; k++)
        printf("%s 0x10=0x%08lx\r\n", hk_ips[k].tag, (unsigned long)REG(hk_ips[k].base, OUT_OFF));

    int bad = 0;
    for (int k = 0; k < HK_N; k++) bad += check(&hk_ips[k]);
    for (int k = 0; k < HK_EK; k++) {
        const hk_arm_t *a = &hk_arm[k];
        const hk_ip_t *ref = 0;
        for (int j = 0; j < HK_N; j++) if (!strcmp(hk_ips[j].task, a->task)) ref = &hk_ips[j];
        int e = 0;
        float x[8];
        if (a->policy_neon)
            for (int i = 0; i < N_RAND; i++) { rand_obs(ref->lo, ref->hi, a->D, x); e += a->policy_neon(x) != a->policy_from_obs(x); }
        printf("%s %s (yalnizca ARM): rastgele %d: NEON!=skaler %d -> %s\r\n", a->task, a->net, N_RAND,
               a->policy_neon ? e : -1, e ? "KALDI" : "GECTI");
        bad += e;
    }
    if (bad) { printf("DOGRULUK KALDI: sureler olculmedi. Ciktiyi inceleyin.\r\n"); return 1; }

    printf("CSV_BASLA\r\nip,task,tag,W,mac,paketleme_ns,fpga_ag_ns,fpga_karar_ns,arm_karar_ns,arm_neon_ns,en_cok_okuma\r\n");
    for (int k = 0; k < HK_N; k++) {
        const hk_ip_t *n = &hk_ips[k];
        for (int j = 0; j < N_IN; j++) { rand_obs(n->lo, n->hi, n->D, xin[j]); n->pack(xin[j], win[j]); }
        double t_pack, f_net, f_dec, a_dec, a_neon = 0;
        maxpoll = 0;
        BATCHED((n->pack(xin[i], wtmp), (int)wtmp[0]), t_pack);
        BATCHED(fpga_op(n->base, n->W, win[i]), f_net);
        BATCHED(fpga_decide(n, xin[i]), f_dec);
        BATCHED(n->policy_from_obs(xin[i]), a_dec);
        if (n->policy_neon) BATCHED(n->policy_neon(xin[i]), a_neon);
        printf("ip,%s,%s,%d,%d,%.1f,%.1f,%.1f,%.1f,%.1f,%u\r\n", n->task, n->tag, n->W, n->macs, t_pack, f_net, f_dec,
               a_dec, a_neon, maxpoll);
    }
    printf("arm,task,net,mac,arm_karar_ns,arm_neon_ns\r\n");
    for (int k = 0; k < HK_EK; k++) {
        const hk_arm_t *a = &hk_arm[k];
        const hk_ip_t *ref = 0;
        for (int j = 0; j < HK_N; j++) if (!strcmp(hk_ips[j].task, a->task)) ref = &hk_ips[j];
        for (int j = 0; j < N_IN; j++) rand_obs(ref->lo, ref->hi, a->D, xin[j]);
        double a_dec, a_neon = 0;
        BATCHED(a->policy_from_obs(xin[i]), a_dec);
        if (a->policy_neon) BATCHED(a->policy_neon(xin[i]), a_neon);
        printf("arm,%s,%s,%d,%.1f,%.1f\r\n", a->task, a->net, a->macs, a_dec, a_neon);
    }
    printf("CSV_BITTI\r\nHK BITTI\r\n");
    return 0;
}
