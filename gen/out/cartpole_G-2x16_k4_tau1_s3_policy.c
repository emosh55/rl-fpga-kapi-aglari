/* Otomatik uretildi: gen/gen_c.py (commit 2204cdc). Elle degistirmeyin. */
#include "cartpole_G-2x16_k4_tau1_s3_policy.h"
#include "thermo.h"

const float policy_thresholds[POLICY_D * POLICY_K] = {
    -0.317375183f, -0.299537212f, -0.278797656f, -0.216303527f,
    -0.176831827f, -0.0397533476f, 0.00723720528f, 0.0518992469f,
    -0.00336342631f, -0.000473849213f, 0.00234250864f, 0.00514554232f,
    -0.206927851f, -0.0399910435f, 0.023906596f, 0.232436135f,
};

void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A])
{
    /* giris bitleri: 15/16 kullaniliyor (madde 2: i. bit = in[i/32] >> i%32) */
    const uint32_t x1 = (in[0] >> 1) & 1u;
    const uint32_t x2 = (in[0] >> 2) & 1u;
    const uint32_t x3 = (in[0] >> 3) & 1u;
    const uint32_t x4 = (in[0] >> 4) & 1u;
    const uint32_t x5 = (in[0] >> 5) & 1u;
    const uint32_t x6 = (in[0] >> 6) & 1u;
    const uint32_t x7 = (in[0] >> 7) & 1u;
    const uint32_t x8 = (in[0] >> 8) & 1u;
    const uint32_t x9 = (in[0] >> 9) & 1u;
    const uint32_t x10 = (in[0] >> 10) & 1u;
    const uint32_t x11 = (in[0] >> 11) & 1u;
    const uint32_t x12 = (in[0] >> 12) & 1u;
    const uint32_t x13 = (in[0] >> 13) & 1u;
    const uint32_t x14 = (in[0] >> 14) & 1u;
    const uint32_t x15 = (in[0] >> 15) & 1u;
    /* katman 1: 16/16 kapi kullaniliyor */
    const uint32_t l1_0 = (x4 & x4) ^ 1u;
    const uint32_t l1_1 = (x11 | x5) ^ 1u;
    const uint32_t l1_2 = x15;
    const uint32_t l1_3 = x13;
    const uint32_t l1_4 = x9 & (x11 ^ 1u);
    const uint32_t l1_5 = x7 ^ 1u;
    const uint32_t l1_6 = x10;
    const uint32_t l1_7 = x14;
    const uint32_t l1_8 = x1 ^ 1u;
    const uint32_t l1_9 = x12;
    const uint32_t l1_10 = (x6 ^ 1u) & x3;
    const uint32_t l1_11 = (x9 | x8) ^ 1u;
    const uint32_t l1_12 = x14;
    const uint32_t l1_13 = x12 ^ 1u;
    const uint32_t l1_14 = x3 ^ 1u;
    const uint32_t l1_15 = x2 | (x15 ^ 1u);
    /* katman 2: 16/16 kapi kullaniliyor */
    const uint32_t l2_0 = (l1_12 | l1_12) ^ 1u;
    const uint32_t l2_1 = (l1_3 & l1_9) ^ 1u;
    const uint32_t l2_2 = l1_8 | (l1_7 ^ 1u);
    const uint32_t l2_3 = l1_5 ^ l1_4;
    const uint32_t l2_4 = l1_8 & l1_13;
    const uint32_t l2_5 = l1_3 ^ 1u;
    const uint32_t l2_6 = l1_13;
    const uint32_t l2_7 = l1_6 | l1_15;
    const uint32_t l2_8 = l1_15 ^ 1u;
    const uint32_t l2_9 = l1_9 & (l1_0 ^ 1u);
    const uint32_t l2_10 = (l1_14 ^ 1u) | l1_10;
    const uint32_t l2_11 = l1_2;
    const uint32_t l2_12 = (l1_2 ^ l1_1) ^ 1u;
    const uint32_t l2_13 = (l1_10 & l1_11) ^ 1u;
    const uint32_t l2_14 = (l1_11 ^ 1u) | l1_4;
    const uint32_t l2_15 = (l1_14 | l1_5) ^ 1u;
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
