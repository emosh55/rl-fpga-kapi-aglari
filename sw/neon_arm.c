/* NEON taban cizgisi: ARM tarafi eniyilenirse sonuclar ne kadar degisir. Platform arty_ps (bitstream yok,
 * PL'ye dokunulmaz), -O2, -ffast-math YOK. Bu dosya vfpv3 ile derlenir; NEON kodu ayri dosyalarda
 * (sw/thermo_neon.c, gen/out/neon/kN_neon.c), her biri kendi #pragma GCC target("fpu=neon") satiriyla.
 * 1. Termometre dogrulugu (3 gorev, D = 4/6/8): NEON = tamsayi anahtarli termometre (thermo_fast.h) her gozlemde,
 *    NEON = sozlesme termometresi (thermo.h) denormal olmayan her gozlemde. Kenar durumlar: her esigin kendisi ve iki
 *    komsu float'i, +-0, +-sonsuz, +-FLT_MAX, rastgele; ayrica denormaller (yalnizca thermo_fast ile).
 * 2. Klasik aglar (16): 200 altin gozlemde skaler ve NEON eylemi = numpy eylemi; rastgele gozlemlerde NEON = skaler.
 *    Dogruluk gecmeden sure olculmez.
 * 3. Sure (100'luk grup medyani / 100, 1024 rastgele gozlem): termometre sayim (satir ici, onceki olcumlerle ayni),
 *    sayim (cagri), NEON (cagri); klasik aglar skaler ve NEON (gozlem -> eylem, ikisi de cagri).
 * Bilgisayarda: -DNEON_HOST ile qemu-arm altinda dogruluk kismi kosar (gen/check_neon.py). */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "thermo.h"
#include "thermo_fast.h"
#include "thermo_count.h"
#include "thermo_neon.h"
#include "klasik_table.h"
#include "neon_table.h"
#include "neon_esik.h"

#ifdef NEON_HOST
#define N_RAND_T 200000
#define N_RAND_K 100000
#else
#include "xparameters.h"
#define N_RAND_T 20000
#define N_RAND_K 10000
#ifndef XPAR_CPU_CORE_CLOCK_FREQ_HZ
#define XPAR_CPU_CORE_CLOCK_FREQ_HZ XPAR_CPU_CORTEXA9_CORE_CLOCK_FREQ_HZ
#endif
#define GT_LO   (*(volatile uint32_t *)0xF8F00200u)
#define GT_HI   (*(volatile uint32_t *)0xF8F00204u)
#define GT_CTRL (*(volatile uint32_t *)0xF8F00208u)
#endif

#define N_IN    1024
#define N_BATCH 100
#define BATCH   100

static uint32_t kt[THERMO_NEON_MAXV][16][4];
static uint32_t keys[128];
static float xin[N_IN][8];
static volatile int sink;
static uint32_t rng = 0x2545F491u;
static inline uint32_t xorshift32(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static inline float f_of(uint32_t b) { float f; memcpy(&f, &b, 4); return f; }
static inline uint32_t b_of(float f) { uint32_t b; memcpy(&b, &f, 4); return b; }
static inline int is_denorm(float f) { uint32_t b = b_of(f) & 0x7FFFFFFFu; return b != 0 && b < 0x00800000u; }

/* sayim termometresinin cagri hali (NEON'la ayni kosulda karsilastirmak icin; satir ici hali de olculur) */
__attribute__((noinline)) void thermo_count_call(const float *x, int dim, const uint32_t *k, uint32_t *w)
{
    thermo_encode_count(x, dim, k, w);
}

/* bir kenar/rastgele deger: esikler, komsulari, ozel degerler, araliktan rastgele */
static float edge_value(const float *T, int d, int denorm)
{
    static const uint32_t sp[] = {0x00000000u, 0x80000000u, 0x7F800000u, 0xFF800000u, 0x7F7FFFFFu, 0xFF7FFFFFu};
    static const uint32_t dn[] = {0x00000001u, 0x80000001u, 0x007FFFFFu, 0x807FFFFFu, 0x00400000u, 0x80400000u};
    uint32_t r = xorshift32();
    if (denorm && (r & 7u) == 0) return f_of(dn[(r >> 3) % 6u]);
    uint32_t kind = r & 3u;
    if (kind == 0) return T[16 * d + (int)((r >> 2) & 15u)];
    if (kind == 1) {   /* esigin bir ust ya da alt komsusu (bit desenine +-1; 0 civarinda da gecerli float verir) */
        uint32_t b = b_of(T[16 * d + (int)((r >> 2) & 15u)]);
        if ((b & 0x7FFFFFFFu) == 0) return f_of((r >> 6) & 1u ? 0x00000001u : 0x80000001u);
        return f_of((r >> 6) & 1u ? b + 1u : b - 1u);
    }
    if (kind == 2 && (r >> 2) % 5u == 0) return f_of(sp[(r >> 5) % 6u]);
    float lo = T[16 * d], hi = T[16 * d + 15], s = hi - lo;   /* cogu zaman: araliktan rastgele */
    return lo - 0.1f * s + 1.2f * s * ((float)(xorshift32() >> 8) / 16777216.0f);
}

#ifndef NEON_HOST
static double ns_per_tick;
static uint32_t bt[N_BATCH];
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
#endif

static void fill_rand(const float *lo, const float *hi, int D)
{
    for (int j = 0; j < N_IN; j++) {
        for (int d = 0; d < D; d++) {
            float sp = hi[d] - lo[d];
            xin[j][d] = lo[d] - 0.1f * sp + 1.2f * sp * ((float)(xorshift32() >> 8) / 16777216.0f);
        }
        for (int d = D; d < 8; d++) xin[j][d] = 0.0f;
    }
}

int main(void)
{
    printf("\r\nneon_arm (NEON taban cizgisi: termometre ve klasik aglar)\r\n");
#ifndef NEON_HOST
    uint32_t ctrl = GT_CTRL;
    if (!(ctrl & 1u)) { GT_CTRL = ctrl | 1u; printf("global timer kapaliydi, acildi\r\n"); }
    ns_per_tick = 1e9 / ((double)XPAR_CPU_CORE_CLOCK_FREQ_HZ / 2.0 / (double)(((GT_CTRL >> 8) & 0xFFu) + 1u));
#endif
#if defined(__OPTIMIZE__)
    printf("derleyici iyilestirmesi acik (__OPTIMIZE__); seviye UserConfig'de\r\n");
#else
    printf("UYARI: -O0 ile derlenmis, sureler gecersiz. UserConfig'de -O2 secin.\r\n");
#endif
    int bad = 0;

    /* 1. termometre dogrulugu */
    for (int g = 0; g < 3; g++) {
        const esik_t *e = &esikler[g];
        if (thermo_neon_keys(e->T, e->D, kt)) { printf("%s: D=%d desteklenmiyor\r\n", e->task, e->D); return 1; }
        thermo_fast_keys(e->T, 16 * e->D, keys);
        long n_f = 0, d_f = 0, n_c = 0, d_c = 0, n_dn = 0;
        for (int it = 0; it < N_RAND_T; it++) {
            float x[8];
            int dn = 0;
            for (int d = 0; d < e->D; d++) { x[d] = edge_value(e->T, d, it & 1); dn |= is_denorm(x[d]); }
            uint32_t wn[4] = {0}, wf[4] = {0}, wc[4] = {0};
            thermo_encode_neon(x, e->D, (const uint32_t (*)[16][4])kt, wn);
            thermo_encode_fast(x, e->D, 16, keys, wf);
            n_f++; d_f += memcmp(wn, wf, sizeof wn) != 0;
            if (dn) { n_dn++; continue; }
            thermo_encode(x, e->D, 16, e->T, wc);
            n_c++; d_c += memcmp(wn, wc, sizeof wn) != 0;
        }
        printf("termometre %s D=%d: NEON = tamsayi %ld/%ld fark %ld; NEON = sozlesme (denormalsiz) %ld/%ld fark %ld; "
               "denormalli gozlem %ld -> %s\r\n", e->task, e->D, n_f - d_f, n_f, d_f, n_c - d_c, n_c, d_c, n_dn,
               (d_f || d_c) ? "KALDI" : "GECTI");
        bad += (d_f || d_c);
    }

    /* 2. klasik ag dogrulugu */
    for (int k = 0; k < KL_N; k++) {
        const kl_net_t *n = &kl_nets[k];
        int eg_s = 0, eg_n = 0, er = 0;
        for (int i = 0; i < KL_GOLD; i++) {
            eg_s += n->policy_from_obs(n->gx[i]) != n->ga[i];
            eg_n += kn_neon[k](n->gx[i]) != n->ga[i];
        }
        for (int it = 0; it < N_RAND_K; it++) {
            float x[8];
            for (int d = 0; d < n->D; d++) {
                float sp = n->hi[d] - n->lo[d];
                x[d] = n->lo[d] - 0.1f * sp + 1.2f * sp * ((float)(xorshift32() >> 8) / 16777216.0f);
            }
            er += kn_neon[k](x) != n->policy_from_obs(x);
        }
        int fail = eg_s || eg_n || er;
        printf("%s %s (bit %d, %d MAC): altin skaler %d hata, NEON %d hata; rastgele %d gozlemde NEON != skaler %d -> %s\r\n",
               n->task, n->net_id, n->bits, n->macs, eg_s, eg_n, N_RAND_K, er, fail ? "KALDI" : "GECTI");
        bad += fail;
    }
    if (bad) { printf("DOGRULUK KALDI: sureler olculmedi. Ciktiyi inceleyin.\r\n"); return 1; }
    printf("DOGRULUK GECTI\r\n");

#ifdef NEON_HOST
    printf("NEON_HOST: sure olcumu yok\r\n");
#else
    /* 3. sureler */
    printf("CSV_BASLA\r\nneon,tur,task,ad,bit,D_ya_da_MAC,skaler_ns,skaler_cagri_ns,neon_ns\r\n");
    for (int g = 0; g < 3; g++) {
        const esik_t *e = &esikler[g];
        float lo[8], hi[8];
        for (int d = 0; d < e->D; d++) { lo[d] = e->T[16 * d]; hi[d] = e->T[16 * d + 15]; }
        thermo_neon_keys(e->T, e->D, kt);
        thermo_fast_keys(e->T, 16 * e->D, keys);
        fill_rand(lo, hi, e->D);
        uint32_t w[4];
        double t_in, t_call, t_neon;
        BATCHED((thermo_encode_count(xin[i], e->D, keys, w), (int)w[0]), t_in);
        BATCHED((thermo_count_call(xin[i], e->D, keys, w), (int)w[0]), t_call);
        BATCHED((thermo_encode_neon(xin[i], e->D, (const uint32_t (*)[16][4])kt, w), (int)w[0]), t_neon);
        printf("neon,termometre,%s,K16,-,%d,%.1f,%.1f,%.1f\r\n", e->task, e->D, t_in, t_call, t_neon);
    }
    for (int k = 0; k < KL_N; k++) {
        const kl_net_t *n = &kl_nets[k];
        fill_rand(n->lo, n->hi, n->D);
        double ts, tn;
        BATCHED(n->policy_from_obs(xin[i]), ts);
        BATCHED(kn_neon[k](xin[i]), tn);
        printf("neon,klasik,%s,%s,%d,%d,%.1f,%.1f,%.1f\r\n", n->task, n->net_id, n->bits, n->macs, ts, ts, tn);
    }
    printf("CSV_BITTI\r\n");
#endif
    printf("NEON BITTI\r\n");
    return 0;
}
