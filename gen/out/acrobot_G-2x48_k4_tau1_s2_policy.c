/* Otomatik uretildi: gen/gen_c.py (commit 2204cdc). Elle degistirmeyin. */
#include "acrobot_G-2x48_k4_tau1_s2_policy.h"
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
    /* giris bitleri: 24/24 kullaniliyor (madde 2: i. bit = in[i/32] >> i%32) */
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
    const uint32_t x16 = (in[0] >> 16) & 1u;
    const uint32_t x17 = (in[0] >> 17) & 1u;
    const uint32_t x18 = (in[0] >> 18) & 1u;
    const uint32_t x19 = (in[0] >> 19) & 1u;
    const uint32_t x20 = (in[0] >> 20) & 1u;
    const uint32_t x21 = (in[0] >> 21) & 1u;
    const uint32_t x22 = (in[0] >> 22) & 1u;
    const uint32_t x23 = (in[0] >> 23) & 1u;
    /* katman 1: 46/48 kapi kullaniliyor */
    const uint32_t l1_0 = x11 | (x9 ^ 1u);
    const uint32_t l1_1 = (x9 ^ 1u) & x5;
    const uint32_t l1_2 = x13 | x0;
    const uint32_t l1_3 = x17 ^ 1u;
    const uint32_t l1_4 = (x16 | x14) ^ 1u;
    const uint32_t l1_5 = (x9 | x1) ^ 1u;
    const uint32_t l1_6 = x6 ^ 1u;
    const uint32_t l1_7 = x8;
    const uint32_t l1_8 = x13;
    const uint32_t l1_9 = (x10 | x3) ^ 1u;
    const uint32_t l1_10 = x6 | x3;
    const uint32_t l1_11 = x17;
    const uint32_t l1_12 = (x22 | x19) ^ 1u;
    const uint32_t l1_13 = x18 ^ 1u;
    const uint32_t l1_14 = x23 | (x14 ^ 1u);
    const uint32_t l1_15 = x14 ^ 1u;
    const uint32_t l1_17 = x18 | x15;
    const uint32_t l1_18 = x19 | (x4 ^ 1u);
    const uint32_t l1_19 = (x1 ^ x10) ^ 1u;
    const uint32_t l1_20 = x0 | x1;
    const uint32_t l1_21 = (x15 ^ x11) ^ 1u;
    const uint32_t l1_22 = x23 ^ 1u;
    const uint32_t l1_23 = x22 ^ 1u;
    const uint32_t l1_24 = (x6 ^ 1u) & x13;
    const uint32_t l1_25 = (x22 | x21) ^ 1u;
    const uint32_t l1_26 = x7 | x4;
    const uint32_t l1_27 = x5 ^ 1u;
    const uint32_t l1_28 = x7 | x21;
    const uint32_t l1_29 = x16;
    const uint32_t l1_30 = x8 | x2;
    const uint32_t l1_31 = x23 ^ 1u;
    const uint32_t l1_32 = (x20 ^ 1u) | x11;
    const uint32_t l1_33 = x7 & x20;
    const uint32_t l1_34 = x19;
    const uint32_t l1_35 = x18 ^ 1u;
    const uint32_t l1_36 = (x11 & x12) ^ 1u;
    const uint32_t l1_37 = (x17 ^ 1u) | x21;
    const uint32_t l1_38 = x20;
    const uint32_t l1_40 = x22;
    const uint32_t l1_41 = (x8 & x8) ^ 1u;
    const uint32_t l1_42 = (x12 ^ x2) ^ 1u;
    const uint32_t l1_43 = (x9 | x21) ^ 1u;
    const uint32_t l1_44 = x18 | x16;
    const uint32_t l1_45 = 1u;
    const uint32_t l1_46 = (x2 | x4) ^ 1u;
    const uint32_t l1_47 = x19 ^ x13;
    /* katman 2: 48/48 kapi kullaniliyor */
    const uint32_t l2_0 = (l1_13 & l1_26) ^ 1u;
    const uint32_t l2_1 = l1_38 ^ 1u;
    const uint32_t l2_2 = l1_4 ^ 1u;
    const uint32_t l2_3 = l1_6 ^ l1_42;
    const uint32_t l2_4 = l1_31 & l1_0;
    const uint32_t l2_5 = l1_1 ^ 1u;
    const uint32_t l2_6 = l1_25 | (l1_26 ^ 1u);
    const uint32_t l2_7 = l1_36 & (l1_41 ^ 1u);
    const uint32_t l2_8 = l1_28 ^ 1u;
    const uint32_t l2_9 = (l1_27 ^ l1_2) ^ 1u;
    const uint32_t l2_10 = l1_32;
    const uint32_t l2_11 = (l1_17 ^ l1_20) ^ 1u;
    const uint32_t l2_12 = l1_23;
    const uint32_t l2_13 = l1_11 & l1_30;
    const uint32_t l2_14 = (l1_5 ^ l1_46) ^ 1u;
    const uint32_t l2_15 = l1_18 | l1_6;
    const uint32_t l2_16 = (l1_29 ^ l1_14) ^ 1u;
    const uint32_t l2_17 = (l1_17 ^ 1u) & l1_43;
    const uint32_t l2_18 = (l1_47 ^ 1u) | l1_24;
    const uint32_t l2_19 = l1_37 & (l1_42 ^ 1u);
    const uint32_t l2_20 = (l1_45 ^ 1u) & l1_19;
    const uint32_t l2_21 = (l1_33 | l1_29) ^ 1u;
    const uint32_t l2_22 = l1_46;
    const uint32_t l2_23 = (l1_7 ^ 1u) & l1_35;
    const uint32_t l2_24 = l1_36 & (l1_12 ^ 1u);
    const uint32_t l2_25 = l1_43 & l1_44;
    const uint32_t l2_26 = l1_12 & l1_30;
    const uint32_t l2_27 = 0u;
    const uint32_t l2_28 = l1_7 & (l1_14 ^ 1u);
    const uint32_t l2_29 = (l1_32 ^ l1_44) ^ 1u;
    const uint32_t l2_30 = l1_35;
    const uint32_t l2_31 = l1_3 & (l1_21 ^ 1u);
    const uint32_t l2_32 = l1_5 | (l1_23 ^ 1u);
    const uint32_t l2_33 = l1_47 ^ l1_9;
    const uint32_t l2_34 = l1_10 | (l1_22 ^ 1u);
    const uint32_t l2_35 = l1_15 ^ l1_27;
    const uint32_t l2_36 = l1_38;
    const uint32_t l2_37 = (l1_33 ^ l1_0) ^ 1u;
    const uint32_t l2_38 = l1_24 ^ l1_21;
    const uint32_t l2_39 = l1_31 ^ 1u;
    const uint32_t l2_40 = l1_40;
    const uint32_t l2_41 = l1_22 ^ 1u;
    const uint32_t l2_42 = (l1_20 ^ l1_3) ^ 1u;
    const uint32_t l2_43 = l1_28;
    const uint32_t l2_44 = (l1_11 & l1_8) ^ 1u;
    const uint32_t l2_45 = l1_2;
    const uint32_t l2_46 = (l1_19 & l1_34) ^ 1u;
    const uint32_t l2_47 = l1_37 ^ l1_1;
    s[0] = (int)(l2_0 + l2_1 + l2_2 + l2_3 + l2_4 + l2_5 + l2_6 + l2_7 + l2_8 + l2_9 + l2_10 + l2_11 + l2_12 + l2_13 + l2_14 + l2_15);
    s[1] = (int)(l2_16 + l2_17 + l2_18 + l2_19 + l2_20 + l2_21 + l2_22 + l2_23 + l2_24 + l2_25 + l2_26 + l2_27 + l2_28 + l2_29 + l2_30 + l2_31);
    s[2] = (int)(l2_32 + l2_33 + l2_34 + l2_35 + l2_36 + l2_37 + l2_38 + l2_39 + l2_40 + l2_41 + l2_42 + l2_43 + l2_44 + l2_45 + l2_46 + l2_47);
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
