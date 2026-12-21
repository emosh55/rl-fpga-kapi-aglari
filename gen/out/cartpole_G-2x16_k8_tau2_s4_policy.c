/* Otomatik uretildi: gen/gen_c.py (commit 2204cdc). Elle degistirmeyin. */
#include "cartpole_G-2x16_k8_tau2_s4_policy.h"
#include "thermo.h"

const float policy_thresholds[POLICY_D * POLICY_K] = {
    -0.332352012f, -0.314996451f, -0.304544926f, -0.296001554f, -0.285118222f, -0.265371442f, -0.227362305f, -0.146514878f,
    -0.202326208f, -0.169746876f, -0.142871723f, -0.0256786291f, 0.00233064429f, 0.025394015f, 0.0449080952f, 0.18274036f,
    -0.00501829106f, -0.00302577997f, -0.00140272314f, 0.000155978501f, 0.00171831984f, 0.00324284378f, 0.00479371473f, 0.00719696237f,
    -0.291617692f, -0.170825273f, -0.055400271f, -0.0264634751f, 0.00347770494f, 0.0620712936f, 0.219642743f, 0.271032959f,
};

void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A])
{
    /* giris bitleri: 22/32 kullaniliyor (madde 2: i. bit = in[i/32] >> i%32) */
    const uint32_t x0 = (in[0] >> 0) & 1u;
    const uint32_t x1 = (in[0] >> 1) & 1u;
    const uint32_t x3 = (in[0] >> 3) & 1u;
    const uint32_t x5 = (in[0] >> 5) & 1u;
    const uint32_t x6 = (in[0] >> 6) & 1u;
    const uint32_t x7 = (in[0] >> 7) & 1u;
    const uint32_t x10 = (in[0] >> 10) & 1u;
    const uint32_t x11 = (in[0] >> 11) & 1u;
    const uint32_t x14 = (in[0] >> 14) & 1u;
    const uint32_t x15 = (in[0] >> 15) & 1u;
    const uint32_t x16 = (in[0] >> 16) & 1u;
    const uint32_t x17 = (in[0] >> 17) & 1u;
    const uint32_t x18 = (in[0] >> 18) & 1u;
    const uint32_t x19 = (in[0] >> 19) & 1u;
    const uint32_t x23 = (in[0] >> 23) & 1u;
    const uint32_t x24 = (in[0] >> 24) & 1u;
    const uint32_t x25 = (in[0] >> 25) & 1u;
    const uint32_t x26 = (in[0] >> 26) & 1u;
    const uint32_t x27 = (in[0] >> 27) & 1u;
    const uint32_t x29 = (in[0] >> 29) & 1u;
    const uint32_t x30 = (in[0] >> 30) & 1u;
    const uint32_t x31 = (in[0] >> 31) & 1u;
    /* katman 1: 16/16 kapi kullaniliyor */
    const uint32_t l1_0 = (x24 & x15) ^ 1u;
    const uint32_t l1_1 = (x19 & x18) ^ 1u;
    const uint32_t l1_2 = (x14 | x23) ^ 1u;
    const uint32_t l1_3 = x16;
    const uint32_t l1_4 = x31;
    const uint32_t l1_5 = x0 ^ 1u;
    const uint32_t l1_6 = x25;
    const uint32_t l1_7 = 0u;
    const uint32_t l1_8 = (x17 ^ 1u) | x11;
    const uint32_t l1_9 = (x10 ^ 1u) & x1;
    const uint32_t l1_10 = x27 & x3;
    const uint32_t l1_11 = x7 | x29;
    const uint32_t l1_12 = x26;
    const uint32_t l1_13 = x5;
    const uint32_t l1_14 = x30;
    const uint32_t l1_15 = x6 ^ 1u;
    /* katman 2: 16/16 kapi kullaniliyor */
    const uint32_t l2_0 = (l1_14 ^ l1_7) ^ 1u;
    const uint32_t l2_1 = (l1_1 ^ l1_8) ^ 1u;
    const uint32_t l2_2 = l1_6 ^ 1u;
    const uint32_t l2_3 = (l1_9 ^ 1u) & l1_5;
    const uint32_t l2_4 = (l1_13 ^ l1_7) ^ 1u;
    const uint32_t l2_5 = l1_2 ^ l1_15;
    const uint32_t l2_6 = l1_11 ^ 1u;
    const uint32_t l2_7 = (l1_3 & l1_3) ^ 1u;
    const uint32_t l2_8 = (l1_15 ^ 1u) | l1_6;
    const uint32_t l2_9 = l1_10;
    const uint32_t l2_10 = l1_14 & l1_2;
    const uint32_t l2_11 = (l1_1 ^ 1u) & l1_12;
    const uint32_t l2_12 = l1_4;
    const uint32_t l2_13 = l1_9 | (l1_0 ^ 1u);
    const uint32_t l2_14 = (l1_0 ^ 1u) | l1_10;
    const uint32_t l2_15 = l1_11 | l1_12;
    s[0] = (int)(l2_0 + l2_1 + l2_2 + l2_3 + l2_4 + l2_5 + l2_6 + l2_7);
    s[1] = (int)(l2_8 + l2_9 + l2_10 + l2_11 + l2_12 + l2_13 + l2_14 + l2_15);
}

int policy(const uint32_t in[POLICY_W])
{
    int s[POLICY_A];
    policy_scores(in, s);
    int best = 0;  /* madde 5: esitlikte en kucuk indeks */
    for (int k = 1; k < POLICY_A; k++)
        if (s[k] > s[best])
            best = k;
    return best;
}

int policy_from_obs(const float x[POLICY_D])
{
    uint32_t w[POLICY_W];
    thermo_encode(x, POLICY_D, POLICY_K, policy_thresholds, w);
    return policy(w);
}
