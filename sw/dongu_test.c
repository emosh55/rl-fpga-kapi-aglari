/* Yonga ustu dongu: CartPole fizigi + termometre + kapi agi + bolum denetcisi PL'de (gen/gen_dongu.py).
 * ARM yalnizca baslangic durumunu yazar, baslatir, bolum bitince okur. Adim basina ARM yok.
 * Platform: arty_dg (dongu bitstream'i). -O2, -ffast-math YOK. Matematik kutuphanesi gerekmez (fizik tamsayi).
 * Veri: gen/out/dongu (gen/gen_dongu.py --board): iki IP icin 120'ser bolum (test tohumlari 20000-20099 + 20 zorlayici
 * rastgele baslangic), Python sabit noktali modelinin (gen/fizik_sabit.py) adim sayisi, son durum ve eylem gunlugu.
 * 1. Dogruluk (PL): her bolumde adim, dustu, son durum, 512 bitlik eylem gunlugu, PL cevrimi = adim x adim basina cevrim.
 * 2. Dogruluk (ARM): ayni dongu ARM'da (dongu_fizik.h ayni sabit noktali adim + tamsayi termometre + ayni ag), ayni denetim.
 * 3. Sure (yalnizca 1-2 GECTI ise, 100 test bolumu): adim basina ns, PL ve ARM; ARM'da yalnizca fizik (kayitli eylemlerle).
 * Bilgisayarda deneme: gcc -O2 -DDONGU_HOST -I gen/out/dongu sw/dongu_test.c gen/out/dongu/<ag>_policy.c (yalnizca 2). */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "dongu_data.h"
#include "dongu_fizik.h"
#include "cartpole_G-2x32_k16_tau3_s0_policy.h"
#include "cartpole_G-2x128_k16_tau8_s0_policy.h"

#define N_TEST 100
#define POLL_MAX 10000000u

#ifndef DONGU_HOST
#include "xparameters.h"
#ifndef XPAR_CPU_CORE_CLOCK_FREQ_HZ
#define XPAR_CPU_CORE_CLOCK_FREQ_HZ XPAR_CPU_CORTEXA9_CORE_CLOCK_FREQ_HZ
#endif
#define REG(b, off) (*(volatile uint32_t *)(uintptr_t)((b) + (off)))
#define GT_LO   (*(volatile uint32_t *)0xF8F00200u)
#define GT_HI   (*(volatile uint32_t *)0xF8F00204u)
#define GT_CTRL (*(volatile uint32_t *)0xF8F00208u)
static double ns_per_tick;
static inline uint64_t gt_read(void)
{
    uint32_t hi, lo, hi2;
    do { hi = GT_HI; lo = GT_LO; hi2 = GT_HI; } while (hi != hi2);
    return ((uint64_t)hi << 32) | lo;
}
#endif

typedef struct {
    const char *ad;
    uint32_t base, const1c;
    int wcyc, n;
    const int32_t *tq;
    const int32_t (*init)[4];
    const int16_t *steps;
    const uint8_t *fell;
    const int32_t (*fin)[4];
    const uint32_t (*log)[16];
    int (*policy)(const uint32_t *in);
} ip_t;

static volatile int32_t sink;
static int pol0(const uint32_t *in) { return d0_policy(in); }
static int pol1(const uint32_t *in) { return d1_policy(in); }

static const ip_t IPS[2] = {
    {D0_NET_ID, D0_BASE, D0_CONST1C, D0_WORD_CYC, D0_N, d0_tq, d0_init, d0_steps, d0_fell, d0_fin, d0_log, pol0},
    {D1_NET_ID, D1_BASE, D1_CONST1C, D1_WORD_CYC, D1_N, d1_tq, d1_init, d1_steps, d1_fell, d1_fin, d1_log, pol1},
};

/* Q24 durum -> termometre kelimeleri (sozlesme bit sirasi: i = d*16 + j, kelime i/32). Esikler sirali: gecilen sayisi. */
static inline void thermo_q(const int32_t *s, const int32_t *tq, uint32_t w[2])
{
    uint32_t m[4];
    for (int d = 0; d < 4; d++) {
        uint32_t c = 0;
        for (int j = 0; j < 16; j++) c += (uint32_t)(s[d] > tq[16 * d + j]);
        m[d] = (uint32_t)((1ull << c) - 1u);
    }
    w[0] = m[0] | (m[1] << 16);
    w[1] = m[2] | (m[3] << 16);
}

/* ARM'da ayni dongu. Donus: adim sayisi; s son durum, lg eylem gunlugu, fell dustu mu. */
static int arm_episode(const ip_t *ip, int ep, int32_t s[4], uint32_t lg[16], int *fell)
{
    uint32_t w[2];
    memcpy(s, ip->init[ep], sizeof(int32_t) * 4);
    memset(lg, 0, sizeof(uint32_t) * 16);
    int n = 0, t = 0;
    while (n < 500) {
        thermo_q(s, ip->tq, w);
        int a = ip->policy(w);
        lg[n >> 5] |= (uint32_t)a << (n & 31);
        t = dg_step(s, a);
        n++;
        if (t) break;
    }
    *fell = t;
    return n;
}

/* Yalnizca fizik: kayitli eylemlerle ayni yorunge (karar yok). */
__attribute__((unused)) static int phys_episode(const ip_t *ip, int ep, int32_t s[4])
{
    memcpy(s, ip->init[ep], sizeof(int32_t) * 4);
    int n = 0;
    while (n < ip->steps[ep]) {
        int a = (int)((ip->log[ep][n >> 5] >> (n & 31)) & 1u);
        dg_step(s, a);
        n++;
    }
    return n;
}

static int check(const ip_t *ip, int ep, int n, int fell, const int32_t s[4], const uint32_t lg[16], const char *mod)
{
    int ok = n == ip->steps[ep] && fell == ip->fell[ep] && memcmp(s, ip->fin[ep], 16) == 0 && memcmp(lg, ip->log[ep], 64) == 0;
    if (!ok)
        printf("  HATA %s %s bolum %d: adim %d (beklenen %d), dustu %d (%d), son x %08lx (%08lx)\r\n", ip->ad, mod, ep, n,
               ip->steps[ep], fell, ip->fell[ep], (unsigned long)(uint32_t)s[0], (unsigned long)(uint32_t)ip->fin[ep][0]);
    return ok;
}

#ifndef DONGU_HOST
static unsigned maxpoll;
/* PL'de bir bolum: baslangic yaz, baslat, bitene kadar bekle. Donus: durum kaydi. */
static uint32_t pl_run(const ip_t *ip, int ep)
{
    for (int i = 0; i < 4; i++) REG(ip->base, 8 + 4 * i) = (uint32_t)ip->init[ep][i];
    REG(ip->base, 0) = 1u;
    __asm__ volatile("dsb" ::: "memory");
    uint32_t st;
    unsigned p = 0;
    do { st = REG(ip->base, 0); p++; } while (((st >> 30) & 3u) != 2u && p < POLL_MAX);
    if (p > maxpoll) maxpoll = p;
    return st;
}

static int pl_episode(const ip_t *ip, int ep, int32_t s[4], uint32_t lg[16], int *fell, uint32_t *cyc)
{
    uint32_t st = pl_run(ip, ep);
    if (((st >> 30) & 3u) != 2u) { printf("  HATA %s bolum %d: PL bitmedi (durum %08lx)\r\n", ip->ad, ep, (unsigned long)st); return -1; }
    for (int i = 0; i < 4; i++) s[i] = (int32_t)REG(ip->base, 8 + 4 * i);
    for (int i = 0; i < 16; i++) lg[i] = REG(ip->base, 0x40 + 4 * i);
    *cyc = REG(ip->base, 0x18);
    *fell = (int)((st >> 29) & 1u);
    return (int)(st & 0x3FFu);
}
#endif

int main(void)
{
    int bad = 0;
    printf("\r\ndongu_test surum 1 (yonga ustu dongu: fizik + termometre + kapi agi PL'de)\r\n");
#ifndef DONGU_HOST
    ns_per_tick = 2e9 / XPAR_CPU_CORE_CLOCK_FREQ_HZ;
    uint32_t ctrl = GT_CTRL;
    if (!(ctrl & 1u)) { GT_CTRL = ctrl | 1u; printf("global timer kapaliydi, acildi\r\n"); }
#if defined(__OPTIMIZE__)
    printf("derleyici iyilestirmesi acik (__OPTIMIZE__)\r\n");
#else
    printf("UYARI: -O0 ile derlenmis, sureler gecersiz. UserConfig'de -O2 secin.\r\n");
#endif
#endif
    for (int k = 0; k < 2; k++) {
        const ip_t *ip = &IPS[k];
        int32_t s[4];
        uint32_t lg[16];
        int fell, n_ok = 0;
#ifndef DONGU_HOST
        uint32_t c1c = REG(ip->base, 0x1C), mx = REG(ip->base, 0x04);
        printf("IP %d %s @0x%08lx: sabit 0x%08lx (beklenen 0x%08lx), en cok adim %lu\r\n", k, ip->ad, (unsigned long)ip->base,
               (unsigned long)c1c, (unsigned long)ip->const1c, (unsigned long)mx);
        if (c1c != ip->const1c || mx != 500) { printf("  HATA: IP yanlis ya da yok (bitstream?)\r\n"); bad++; continue; }
        int n_pl = 0;
        for (int ep = 0; ep < ip->n; ep++) {
            uint32_t cyc;
            int n = pl_episode(ip, ep, s, lg, &fell, &cyc);
            int ok = n >= 0 && check(ip, ep, n, fell, s, lg, "PL");
            if (ok && cyc != (uint32_t)(n * ip->wcyc)) {
                printf("  HATA %s PL bolum %d: cevrim %lu, beklenen %d\r\n", ip->ad, ep, (unsigned long)cyc, n * ip->wcyc);
                ok = 0;
            }
            n_pl += ok;
        }
        printf("  PL : %d/%d bolum birebir (adim, dustu, son durum, eylem gunlugu, cevrim)\r\n", n_pl, ip->n);
        bad += ip->n - n_pl;
#endif
        for (int ep = 0; ep < ip->n; ep++) {
            int n = arm_episode(ip, ep, s, lg, &fell);
            n_ok += check(ip, ep, n, fell, s, lg, "ARM");
        }
        printf("  ARM: %d/%d bolum birebir\r\n", n_ok, ip->n);
        bad += ip->n - n_ok;
        int R = 0;
        for (int ep = 0; ep < N_TEST; ep++) R += ip->steps[ep];
        printf("  test bolumleri (20000-20099) ortalama odul %d.%02d\r\n", R / N_TEST, R % N_TEST);
    }
    if (bad) { printf("DONGU KALDI (%d hata): sureler olculmedi. Ciktiyi inceleyin.\r\n", bad); return 1; }
    printf("DONGU GECTI: iki IP, PL ve ARM, 120'ser bolum Python modeliyle bit bit ayni\r\n");
#ifndef DONGU_HOST
    printf("CSV_BASLA\r\ndongu,ag,mod,adim,ns_adim,pl_cevrim_adim,en_cok_okuma\r\n");
    for (int k = 0; k < 2; k++) {
        const ip_t *ip = &IPS[k];
        int32_t s[4];
        uint32_t lg[16];
        int fell, steps = 0;
        uint64_t cyc_sum = 0;
        maxpoll = 0;
        uint64_t t0 = gt_read();
        for (int ep = 0; ep < N_TEST; ep++) { uint32_t st = pl_run(ip, ep); steps += (int)(st & 0x3FFu); }
        uint64_t t = gt_read() - t0;
        for (int ep = 0; ep < N_TEST; ep++) { pl_run(ip, ep); cyc_sum += REG(ip->base, 0x18); }
        printf("dongu,%s,PL,%d,%.1f,%.2f,%u\r\n", ip->ad, steps, (double)t * ns_per_tick / steps, (double)cyc_sum / steps, maxpoll);
        steps = 0;
        t0 = gt_read();
        for (int ep = 0; ep < N_TEST; ep++) { steps += arm_episode(ip, ep, s, lg, &fell); sink = s[0]; }
        t = gt_read() - t0;
        printf("dongu,%s,ARM,%d,%.1f,,\r\n", ip->ad, steps, (double)t * ns_per_tick / steps);
        steps = 0;
        t0 = gt_read();
        for (int ep = 0; ep < N_TEST; ep++) { steps += phys_episode(ip, ep, s); sink = s[0]; }
        t = gt_read() - t0;
        printf("dongu,%s,ARM_fizik,%d,%.1f,,\r\n", ip->ad, steps, (double)t * ns_per_tick / steps);
    }
    printf("CSV_BITTI\r\n");
#endif
    printf("DONGU BITTI\r\n");
    return 0;
}
