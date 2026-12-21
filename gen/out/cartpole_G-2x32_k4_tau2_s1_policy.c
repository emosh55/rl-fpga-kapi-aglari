/* Otomatik uretildi: gen/gen_c.py (commit 2204cdc). Elle degistirmeyin. */
#include "cartpole_G-2x32_k4_tau2_s1_policy.h"
#include "thermo.h"

const float policy_thresholds[POLICY_D * POLICY_K] = {
    -0.317375183f, -0.299537212f, -0.278797656f, -0.216303527f,
    -0.176831827f, -0.0397533476f, 0.00723720528f, 0.0518992469f,
    -0.00336342631f, -0.000473849213f, 0.00234250864f, 0.00514554232f,
    -0.206927851f, -0.0399910435f, 0.023906596f, 0.232436135f,
};

void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A])
{
    /* giris bitleri: 16/16 kullaniliyor (madde 2: i. bit = in[i/32] >> i%32) */
    const uint32_t x0 = (in[0] >> 0) & 1u;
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
    /* katman 1: 31/32 kapi kullaniliyor */
    const uint32_t l1_0 = x13 & x14;
    const uint32_t l1_1 = (x2 | x6) ^ 1u;
    const uint32_t l1_2 = x7 ^ x3;
    const uint32_t l1_3 = x2;
    const uint32_t l1_4 = x5 ^ x8;
    const uint32_t l1_5 = x0 | (x10 ^ 1u);
    const uint32_t l1_6 = x11 | (x4 ^ 1u);
    const uint32_t l1_7 = (x6 | x15) ^ 1u;
    const uint32_t l1_8 = (x11 & x7) ^ 1u;
    const uint32_t l1_9 = x1 & x3;
    const uint32_t l1_10 = x15;
    const uint32_t l1_11 = x11;
    const uint32_t l1_12 = x8 & x12;
    const uint32_t l1_13 = (x3 & x1) ^ 1u;
    const uint32_t l1_14 = x12 ^ 1u;
    const uint32_t l1_15 = x15 & (x5 ^ 1u);
    const uint32_t l1_16 = x2;
    const uint32_t l1_17 = x9 & (x1 ^ 1u);
    const uint32_t l1_18 = x13 ^ 1u;
    const uint32_t l1_19 = x5 | x6;
    const uint32_t l1_20 = (x4 ^ 1u) | x5;
    const uint32_t l1_22 = x2 ^ x3;
    const uint32_t l1_23 = x0 | x9;
    const uint32_t l1_24 = x12 ^ 1u;
    const uint32_t l1_25 = x15 ^ 1u;
    const uint32_t l1_26 = x0;
    const uint32_t l1_27 = x13;
    const uint32_t l1_28 = x7 ^ 1u;
    const uint32_t l1_29 = x14 ^ 1u;
    const uint32_t l1_30 = x14;
    const uint32_t l1_31 = x13 ^ 1u;
    /* katman 2: 32/32 kapi kullaniliyor */
    const uint32_t l2_0 = l1_11 ^ 1u;
    const uint32_t l2_1 = (l1_27 & l1_16) ^ 1u;
    const uint32_t l2_2 = l1_9 ^ l1_22;
    const uint32_t l2_3 = l1_7;
    const uint32_t l2_4 = (l1_26 & l1_19) ^ 1u;
    const uint32_t l2_5 = l1_17 ^ l1_28;
    const uint32_t l2_6 = l1_25;
    const uint32_t l2_7 = l1_29 & (l1_30 ^ 1u);
    const uint32_t l2_8 = l1_6 & (l1_1 ^ 1u);
    const uint32_t l2_9 = l1_8 ^ l1_4;
    const uint32_t l2_10 = l1_18;
    const uint32_t l2_11 = l1_14;
    const uint32_t l2_12 = (l1_5 ^ l1_7) ^ 1u;
    const uint32_t l2_13 = l1_20 & (l1_12 ^ 1u);
    const uint32_t l2_14 = (l1_10 & l1_10) ^ 1u;
    const uint32_t l2_15 = (l1_25 ^ l1_13) ^ 1u;
    const uint32_t l2_16 = l1_24 ^ 1u;
    const uint32_t l2_17 = l1_15;
    const uint32_t l2_18 = l1_0 | l1_1;
    const uint32_t l2_19 = l1_5 & l1_16;
    const uint32_t l2_20 = l1_18 ^ l1_2;
    const uint32_t l2_21 = l1_2 ^ 1u;
    const uint32_t l2_22 = l1_15;
    const uint32_t l2_23 = (l1_17 ^ 1u) | l1_11;
    const uint32_t l2_24 = (l1_0 ^ l1_26) ^ 1u;
    const uint32_t l2_25 = l1_23 & (l1_29 ^ 1u);
    const uint32_t l2_26 = l1_14 ^ 1u;
    const uint32_t l2_27 = l1_31 ^ 1u;
    const uint32_t l2_28 = (l1_24 | l1_6) ^ 1u;
    const uint32_t l2_29 = l1_3 & l1_27;
    const uint32_t l2_30 = (l1_19 ^ l1_9) ^ 1u;
    const uint32_t l2_31 = l1_12;
    s[0] = (int)(l2_0 + l2_1 + l2_2 + l2_3 + l2_4 + l2_5 + l2_6 + l2_7 + l2_8 + l2_9 + l2_10 + l2_11 + l2_12 + l2_13 + l2_14 + l2_15);
    s[1] = (int)(l2_16 + l2_17 + l2_18 + l2_19 + l2_20 + l2_21 + l2_22 + l2_23 + l2_24 + l2_25 + l2_26 + l2_27 + l2_28 + l2_29 + l2_30 + l2_31);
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
