/* Otomatik uretildi: gen/gen_c.py (commit 2204cdc). Elle degistirmeyin. */
#include "acrobot_G-2x24_k4_tau1_s2_policy.h"
#include "thermo.h"

const float policy_thresholds[POLICY_D * POLICY_K] = {
    0.205524981f, 0.635274231f, 0.86834532f, 0.983181119f,
    -0.748828948f, -0.178342238f, 0.181833088f, 0.75226301f,
    -0.672136784f, 0.131255582f, 0.608215034f, 0.901469767f,
    -0.777336955f, -0.265115589f, 0.248521909f, 0.76813513f,
    -1.986009f, -0.424502164f, 0.464139253f, 2.00887346f,
    -2.70171595f, -0.732781649f, 0.872009635f, 2.87605548f,
};

void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A])
{
    /* giris bitleri: 21/24 kullaniliyor (madde 2: i. bit = in[i/32] >> i%32) */
    const uint32_t x0 = (in[0] >> 0) & 1u;
    const uint32_t x2 = (in[0] >> 2) & 1u;
    const uint32_t x3 = (in[0] >> 3) & 1u;
    const uint32_t x4 = (in[0] >> 4) & 1u;
    const uint32_t x5 = (in[0] >> 5) & 1u;
    const uint32_t x6 = (in[0] >> 6) & 1u;
    const uint32_t x7 = (in[0] >> 7) & 1u;
    const uint32_t x8 = (in[0] >> 8) & 1u;
    const uint32_t x9 = (in[0] >> 9) & 1u;
    const uint32_t x10 = (in[0] >> 10) & 1u;
    const uint32_t x12 = (in[0] >> 12) & 1u;
    const uint32_t x13 = (in[0] >> 13) & 1u;
    const uint32_t x15 = (in[0] >> 15) & 1u;
    const uint32_t x16 = (in[0] >> 16) & 1u;
    const uint32_t x17 = (in[0] >> 17) & 1u;
    const uint32_t x18 = (in[0] >> 18) & 1u;
    const uint32_t x19 = (in[0] >> 19) & 1u;
    const uint32_t x20 = (in[0] >> 20) & 1u;
    const uint32_t x21 = (in[0] >> 21) & 1u;
    const uint32_t x22 = (in[0] >> 22) & 1u;
    const uint32_t x23 = (in[0] >> 23) & 1u;
    /* katman 1: 23/24 kapi kullaniliyor */
    const uint32_t l1_0 = x18;
    const uint32_t l1_1 = x23;
    const uint32_t l1_2 = (x19 | x8) ^ 1u;
    const uint32_t l1_4 = x8 ^ 1u;
    const uint32_t l1_5 = x13 | x10;
    const uint32_t l1_6 = x0 | x5;
    const uint32_t l1_7 = x6;
    const uint32_t l1_8 = x22;
    const uint32_t l1_9 = 0u;
    const uint32_t l1_10 = x19;
    const uint32_t l1_11 = x20 & (x17 ^ 1u);
    const uint32_t l1_12 = x12 & x7;
    const uint32_t l1_13 = x21 ^ 1u;
    const uint32_t l1_14 = (x3 ^ 1u) | x15;
    const uint32_t l1_15 = 1u;
    const uint32_t l1_16 = x9 & x22;
    const uint32_t l1_17 = x16 ^ 1u;
    const uint32_t l1_18 = (x5 & x20) ^ 1u;
    const uint32_t l1_19 = x2 | x0;
    const uint32_t l1_20 = x21 ^ 1u;
    const uint32_t l1_21 = x4 ^ 1u;
    const uint32_t l1_22 = x18 | x15;
    const uint32_t l1_23 = x16 ^ 1u;
    /* katman 2: 24/24 kapi kullaniliyor */
    const uint32_t l2_0 = (l1_1 | l1_16) ^ 1u;
    const uint32_t l2_1 = (l1_6 & l1_11) ^ 1u;
    const uint32_t l2_2 = (l1_4 ^ 1u) & l1_0;
    const uint32_t l2_3 = l1_5;
    const uint32_t l2_4 = l1_16 ^ 1u;
    const uint32_t l2_5 = l1_12 ^ 1u;
    const uint32_t l2_6 = (l1_7 | l1_8) ^ 1u;
    const uint32_t l2_7 = l1_20;
    const uint32_t l2_8 = l1_15 ^ 1u;
    const uint32_t l2_9 = l1_15 ^ 1u;
    const uint32_t l2_10 = l1_2;
    const uint32_t l2_11 = l1_20 & l1_9;
    const uint32_t l2_12 = l1_17 & (l1_14 ^ 1u);
    const uint32_t l2_13 = l1_9 & l1_10;
    const uint32_t l2_14 = l1_2 & (l1_8 ^ 1u);
    const uint32_t l2_15 = l1_17 & (l1_1 ^ 1u);
    const uint32_t l2_16 = l1_13 ^ 1u;
    const uint32_t l2_17 = l1_13 ^ 1u;
    const uint32_t l2_18 = (l1_21 | l1_22) ^ 1u;
    const uint32_t l2_19 = l1_23;
    const uint32_t l2_20 = l1_10 ^ 1u;
    const uint32_t l2_21 = l1_18 ^ 1u;
    const uint32_t l2_22 = (l1_21 & l1_4) ^ 1u;
    const uint32_t l2_23 = (l1_19 & l1_5) ^ 1u;
    s[0] = (int)(l2_0 + l2_1 + l2_2 + l2_3 + l2_4 + l2_5 + l2_6 + l2_7);
    s[1] = (int)(l2_8 + l2_9 + l2_10 + l2_11 + l2_12 + l2_13 + l2_14 + l2_15);
    s[2] = (int)(l2_16 + l2_17 + l2_18 + l2_19 + l2_20 + l2_21 + l2_22 + l2_23);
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
