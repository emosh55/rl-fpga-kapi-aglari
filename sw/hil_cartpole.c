/* CartPole kapali dongu (HIL): fizik ARM'da (sw/hil_fizik.h, double), karar FPGA'da (M2 IP'si cp 2x128 t8 s0).
 * Platform: arty_gn (M2 bitstream'i, yeni bitstream yok). -O2, -ffast-math YOK, UserConfig'de kutuphane "m".
 * Veri: gen/out/hil/hil_data.h (gen/gen_hil.py): test tohumlari 20000-20099'un baslangic durumlari; her politika icin
 * gymnasium + Python referansiyla oynanan bolum odulleri ve bolum sonundaki durum (onaltilik double, birebir).
 * Surum 2: surum 1'in ARM modu sozlesme termometresini kullaniyordu; ARM artik sayim termometresi (FPGA ile ayni),
 * eski yol ARM_eski. "kayit" modlari dogruluk kosusunda kaydedilen eylemleri aynen oynatir (ayni yorunge, karar yok):
 * dongudeki fizik + gozlem payi, karar suresi = mod - kendi kaydi.
 * Surum 3 (2026-11-23): yalnizca ARM'da uc politika daha: yeten en kucuk kapi agi (2x32 t3, sayim termometresi) ve
 * H3'un iki dogrusal politikasi (float, 4 bit; gen/out/klasik). Her bolumde odul VE son durum beklenenle ayni olmali.
 * Surum 4 (2026-11-23): surum 3'te kartta 3 bolumun son durumu Python'dakinden son bitlerde farkli cikti (oduller ve
 * kararlar ayni, butun modlarda ayni bolumler: fizik/libm). Gecme kosulu tahmin dosyasindaki gibi: her bolumun odulu
 * beklenenle ayni, adimlarda FPGA = ARM_eski, gecersiz okuma 0; ayrica ayni yorungeyi paylasan modlarin (FPGA, ARM,
 * ARM_eski, kayit ...) son durumlari kartta birbirine bit bit esit olmali. Python'dan son durum ve eylem dizisi farki
 * BILGI olarak sayilir ve farkli bolumlerin son durumu onaltilik yazilir (bulutta newlib esiyle karsilastirmak icin).
 * 1. Dogruluk: her mod 100 bolum; FPGA modunda her adimda ARM_eski karari da karsilastirilir.
 * 2. Sure: kontrol dongusunun adim basina suresi (gozlem + karar + fizik), her modda; ayrica yalnizca fizik.
 * Bilgisayarda deneme: gcc -O2 -ffp-contract=off -DHIL_HOST ... -lm (FPGA yerine ARM agi, sure olcumu yok). */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "hil_data.h"
#include "hil_fizik.h"
#include "thermo_count.h"
#include "cartpole_G-2x128_k16_tau8_s0_policy.h"
#include "cartpole_G-2x32_k16_tau3_s0_policy.h"
#include "k0_klasik.h"   /* cartpole_K-lin_b4_s0: dogrusal, 4 bit */
#include "k2_klasik.h"   /* cartpole_K-lin_b0_s0: dogrusal, float */

#define BASE     0x43C00000u
#define OUT_OFF  0x10u
#define VALID    0x80000000u
#define POLL_MAX 1000
#define N_BATCH  100
#define BATCH    100

#ifndef HIL_HOST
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

static uint32_t keys[Q0_POLICY_D * Q0_POLICY_K], keys1[Q1_POLICY_D * Q1_POLICY_K];
static unsigned n_invalid;
#ifndef HIL_HOST
static unsigned maxpoll;
#endif
static int R_got[HIL_N];
static volatile int sink;
static volatile float sink_o;
static uint8_t act_log[4][HIL_N][500];   /* politika basina dogruluk kosusundaki eylemler (kayit modlari icin) */
static uint8_t (*cur_log)[500];
static int cur_ep, cur_t, recording;
static cp_state_t s_end;                  /* son bolumun bitis durumu */
static cp_state_t s_board[4][HIL_N];      /* kaydeden modun karttaki son durumlari (modlar arasi karsilastirma) */
static const uint8_t (*cur_A)[63];        /* NULL degilse beklenen eylem dizisi; ilk fark first_adiff'e */
static int first_adiff;

/* FPGA karari: sayim termometresi, W=2 kelime yaz, gecerli olana kadar 0x10'u oku. */
static int fpga_decide(const float *o)
{
    uint32_t w[Q0_POLICY_W];
    thermo_encode_count(o, Q0_POLICY_D, keys, w);
#ifdef HIL_HOST
    return q0_policy(w);
#else
    REG(BASE, 0x0u) = w[0];
    REG(BASE, 0x4u) = w[1];
    uint32_t n = 0, r;
    do { r = REG(BASE, OUT_OFF); n++; } while (!(r & VALID) && n < POLL_MAX);
    if (n > maxpoll) maxpoll = n;
    if (!(r & VALID)) n_invalid++;
    return (int)(r & 1u);
#endif
}
/* ARM, FPGA moduyla ayni sayim termometresi + ayni ag (adil karsilastirma). */
static int arm_decide(const float *o)
{
    uint32_t w[Q0_POLICY_W];
    thermo_encode_count(o, Q0_POLICY_D, keys, w);
    return q0_policy(w);
}
/* ARM, sozlesme termometresi (thermo.h) ile: surum 1'in ARM modu. */
static int arm_eski_decide(const float *o) { return q0_policy_from_obs(o); }
/* Yalnizca ARM: yeten en kucuk kapi agi 2x32 t3 (sayim termometresi) ve iki dogrusal politika. */
static int arm32_decide(const float *o)
{
    uint32_t w[Q1_POLICY_W];
    thermo_encode_count(o, Q1_POLICY_D, keys1, w);
    return q1_policy(w);
}
static int lin_f32_decide(const float *o) { return k2_policy_from_obs(o); }
static int lin_b4_decide(const float *o) { return k0_policy_from_obs(o); }
/* kayit: dogruluk kosusundaki eylemi oynatir; gozlem yine hesaplanir (derleyici atmasin diye toplami yazilir). */
static int replay_decide(const float *o)
{
    sink_o = o[0] + o[1] + o[2] + o[3];
    return cur_log[cur_ep][cur_t];
}

/* Bir bolum: odul = adim sayisi (en fazla 500, gymnasium TimeLimit). n_diff != NULL ise her adimda ARM_eski ile
 * karsilastir. recording ise eylemleri act_log'a yaz. */
static int episode(int ep, int (*decide)(const float *), unsigned *n_diff)
{
    cp_state_t s = {hil_s0[ep][0], hil_s0[ep][1], hil_s0[ep][2], hil_s0[ep][3]};
    float o[4];
    int R = 0;
    cur_ep = ep;
    first_adiff = -1;
    while (R < 500) {
        cp_obs(&s, o);
        cur_t = R;
        int a = decide(o);
        if (n_diff) *n_diff += (unsigned)(a != arm_eski_decide(o));
        if (recording) cur_log[ep][R] = (uint8_t)a;
        if (cur_A && first_adiff < 0 && a != ((cur_A[ep][R >> 3] >> (R & 7)) & 1)) first_adiff = R;
        R++;
        if (cp_step(&s, a)) break;
    }
    s_end = s;
    return R;
}

typedef struct {
    const char *ad;
    int (*decide)(const float *);
    int log;                    /* act_log satiri: kaydedilen ya da oynatilan */
    int rec;                    /* dogruluk kosusunda eylemleri kaydet */
    const uint16_t *R;          /* beklenen oduller */
    const double (*sT)[4];      /* beklenen son durumlar */
    const uint8_t (*A)[63];     /* beklenen eylem dizileri */
    int x100;                   /* beklenen ortalama x 100 */
} mod_t;
static const mod_t MODS[] = {
    {"FPGA", fpga_decide, 0, 1, hil_R, hil_sT, hil_A, HIL_TEST_R_X100},
    {"ARM", arm_decide, 0, 0, hil_R, hil_sT, hil_A, HIL_TEST_R_X100},
    {"ARM_eski", arm_eski_decide, 0, 0, hil_R, hil_sT, hil_A, HIL_TEST_R_X100},
    {"kayit", replay_decide, 0, 0, hil_R, hil_sT, hil_A, HIL_TEST_R_X100},
    {"ARM_2x32", arm32_decide, 1, 1, hil_R_2x32, hil_sT_2x32, hil_A_2x32, HIL_TEST_R_X100_2X32},
    {"kayit_2x32", replay_decide, 1, 0, hil_R_2x32, hil_sT_2x32, hil_A_2x32, HIL_TEST_R_X100_2X32},
    {"lin_f32", lin_f32_decide, 2, 1, hil_R_lin0, hil_sT_lin0, hil_A_lin0, HIL_TEST_R_X100_LIN0},
    {"kayit_lin_f32", replay_decide, 2, 0, hil_R_lin0, hil_sT_lin0, hil_A_lin0, HIL_TEST_R_X100_LIN0},
    {"lin_b4", lin_b4_decide, 3, 1, hil_R_lin4, hil_sT_lin4, hil_A_lin4, HIL_TEST_R_X100_LIN4},
    {"kayit_lin_b4", replay_decide, 3, 0, hil_R_lin4, hil_sT_lin4, hil_A_lin4, HIL_TEST_R_X100_LIN4},
};
#define N_MODS ((int)(sizeof MODS / sizeof MODS[0]))

static void print_state_hex(const cp_state_t *st)
{
    const double *v = &st->x;
    for (int k = 0; k < 4; k++) {
        uint32_t w[2];
        memcpy(w, &v[k], 8);
        printf(" %08lx%08lx", (unsigned long)w[1], (unsigned long)w[0]);   /* kucuk uclu: w[1] ust yari */
    }
}

static int n_info;   /* Python'dan son durum ya da eylem farki olan bolum (bilgi) */

/* 100 bolum; odulu farkli ya da kartta ayni yorungeyi paylasan modla son durumu farkli bolum sayisini dondurur. */
static int run_all(const mod_t *m, unsigned *n_diff)
{
    int n_R = 0, n_state = 0, n_act = 0, n_inter = 0, sum = 0, shown = 0;
    cur_log = act_log[m->log];
    recording = m->rec;
    cur_A = m->A;
    for (int ep = 0; ep < HIL_N; ep++) {
        R_got[ep] = episode(ep, m->decide, n_diff);
        sum += R_got[ep];
        int r_ok = R_got[ep] == m->R[ep];
        int st_ok = memcmp(&s_end, m->sT[ep], sizeof s_end) == 0;
        int a_ok = first_adiff < 0;
        int in_ok = 1;
        if (m->rec) s_board[m->log][ep] = s_end;
        else in_ok = memcmp(&s_end, &s_board[m->log][ep], sizeof s_end) == 0;
        n_R += !r_ok; n_state += !st_ok; n_act += !a_ok; n_inter += !in_ok;
        if (m->rec && (!st_ok || !a_ok)) n_info++;
        if ((!r_ok || !in_ok || (m->rec && (!st_ok || !a_ok))) && shown < 8) {
            printf("  %s: bolum %d (tohum %d): odul %d (beklenen %d), ilk eylem farki adim %d, kart son durumu",
                   m->ad, ep, 20000 + ep, R_got[ep], m->R[ep], first_adiff);
            print_state_hex(&s_end);
            printf("%s\r\n", in_ok ? "" : "  KART MODLARI ARASI FARKLI");
            shown++;
        }
    }
    recording = 0;
    cur_A = NULL;
    printf("%s: %d bolum, ortalama odul %d.%02d (beklenen %d.%02d), odulu farkli %d, kart modlari arasi farkli %d; "
           "bilgi: Python'dan eylem dizisi farkli %d, son durumu farkli %d",
           m->ad, HIL_N, sum / HIL_N, sum % HIL_N, m->x100 / 100, m->x100 % 100, n_R, n_inter, n_act, n_state);
    return n_R + n_inter;
}

int main(void)
{
    printf("\r\nhil_cartpole surum 4 (CartPole kapali dongu: fizik ARM'da, karar FPGA'da, ag %s)\r\n", HIL_NET_ID);
#ifndef HIL_HOST
    uint32_t ctrl = GT_CTRL;
    if (!(ctrl & 1u)) { GT_CTRL = ctrl | 1u; printf("global timer kapaliydi, acildi\r\n"); }
    ns_per_tick = 1e9 / ((double)XPAR_CPU_CORE_CLOCK_FREQ_HZ / 2.0 / (double)(((GT_CTRL >> 8) & 0xFFu) + 1u));
#if defined(__OPTIMIZE__)
    printf("derleyici iyilestirmesi acik (__OPTIMIZE__); seviye UserConfig'de\r\n");
#else
    printf("UYARI: -O0 ile derlenmis, sureler gecersiz. UserConfig'de -O2 secin.\r\n");
#endif
    /* FPGA programli degilse bu okuma hic donmez: Run'i durdurun, bir sey bozulmaz. */
    printf("cp 2x128 IP 0x10=0x%08lx\r\n", (unsigned long)REG(BASE, OUT_OFF));
#endif
    for (int j = 1; j < Q0_POLICY_D * Q0_POLICY_K; j++)
        if (j % 16 && q0_policy_thresholds[j] < q0_policy_thresholds[j - 1]) {
            printf("ESIKLER SIRALI DEGIL: sayim termometresi kullanilamaz\r\n"); return 1; }
    for (int j = 1; j < Q1_POLICY_D * Q1_POLICY_K; j++)
        if (j % 16 && q1_policy_thresholds[j] < q1_policy_thresholds[j - 1]) {
            printf("ESIKLER SIRALI DEGIL (2x32)\r\n"); return 1; }
    thermo_fast_keys(q0_policy_thresholds, Q0_POLICY_D * Q0_POLICY_K, keys);
    thermo_fast_keys(q1_policy_thresholds, Q1_POLICY_D * Q1_POLICY_K, keys1);

    unsigned n_diff = 0;
    int bad = 0;
    for (int k = 0; k < N_MODS; k++) {
        bad += run_all(&MODS[k], k == 0 ? &n_diff : NULL);
        if (k == 0) {
            printf(", adimda FPGA != ARM_eski %u, gecersiz okuma %u", n_diff, n_invalid);
            bad += (int)n_diff + (int)n_invalid;
        }
        printf("\r\n");
    }
    if (bad) { printf("HIL KALDI: sureler olculmedi. Ciktiyi inceleyin.\r\n"); return 1; }
    printf("HIL GECTI: %d modun hepsinde 100 bolumun odulu beklenenle ayni, ayni yorungeyi paylasan modlar kartta bit bit "
           "ayni; Python'dan son bit farki olan bolum (bilgi): %d\r\n", N_MODS, n_info);

#ifndef HIL_HOST
    printf("CSV_BASLA\r\nhil,mod,adim,ns_adim,en_cok_okuma\r\n");
    for (int m = 0; m < N_MODS; m++) {
        maxpoll = 0;
        cur_log = act_log[MODS[m].log];
        int steps = 0;
        uint64_t t0 = gt_read();
        for (int ep = 0; ep < HIL_N; ep++) steps += episode(ep, MODS[m].decide, NULL);
        uint64_t t = gt_read() - t0;
        printf("hil,%s,%d,%.1f,%u\r\n", MODS[m].ad, steps, (double)t * ns_per_tick / steps, m == 0 ? maxpoll : 0u);
    }
    /* yalnizca fizik: 100'luk grup medyani / 100 (baslangic durumlarindan, eylem sirayla 0/1) */
    static uint32_t bt[N_BATCH];
    for (int b = 0; b < N_BATCH; b++) {
        cp_state_t s = {hil_s0[b][0], hil_s0[b][1], hil_s0[b][2], hil_s0[b][3]};
        uint64_t t0 = gt_read();
        for (int q = 0; q < BATCH; q++) sink = cp_step(&s, q & 1);
        bt[b] = (uint32_t)(gt_read() - t0);
    }
    for (int i = 1; i < N_BATCH; i++)   /* kucuk dizi: ekleme siralamasi */
        for (int j = i; j > 0 && bt[j] < bt[j - 1]; j--) { uint32_t t = bt[j]; bt[j] = bt[j - 1]; bt[j - 1] = t; }
    printf("fizik,ns_adim\r\nfizik,%.1f\r\n", bt[N_BATCH / 2] * ns_per_tick / BATCH);
    printf("CSV_BITTI\r\n");
#endif
    printf("HIL BITTI\r\n");
    return 0;
}
