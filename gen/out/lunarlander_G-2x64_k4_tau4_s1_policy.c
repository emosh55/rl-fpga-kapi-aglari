/* Otomatik uretildi: gen/gen_c.py (commit 2204cdc). Elle degistirmeyin. */
#include "lunarlander_G-2x64_k4_tau4_s1_policy.h"
#include "thermo.h"

const float policy_thresholds[POLICY_D * POLICY_K] = {
    -0.160327852f, -0.0526325256f, 0.0402178168f, 0.132765338f,
    -0.0010515952f, 0.195525378f, 0.552779496f, 0.976396799f,
    -0.0903792158f, -0.00172255968f, 0.0170851722f, 0.120589934f,
    -0.303369999f, -0.255390167f, -0.215689316f, -1.55342462e-07f,
    -0.0574988909f, -0.0116735231f, 0.00362274447f, 0.0449171886f,
    -0.0371514596f, -0.00220250804f, 0.00441310089f, 0.0354342423f,
    0.0f, 0.0f, 0.0f, 1.0f,
    0.0f, 0.0f, 0.0f, 1.0f,
};

void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A])
{
    /* giris bitleri: 32/32 kullaniliyor (madde 2: i. bit = in[i/32] >> i%32) */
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
    const uint32_t x24 = (in[0] >> 24) & 1u;
    const uint32_t x25 = (in[0] >> 25) & 1u;
    const uint32_t x26 = (in[0] >> 26) & 1u;
    const uint32_t x27 = (in[0] >> 27) & 1u;
    const uint32_t x28 = (in[0] >> 28) & 1u;
    const uint32_t x29 = (in[0] >> 29) & 1u;
    const uint32_t x30 = (in[0] >> 30) & 1u;
    const uint32_t x31 = (in[0] >> 31) & 1u;
    /* katman 1: 62/64 kapi kullaniliyor */
    const uint32_t l1_0 = x8;
    const uint32_t l1_1 = x23 & x9;
    const uint32_t l1_2 = (x15 ^ 1u) | x19;
    const uint32_t l1_3 = x6 | (x30 ^ 1u);
    const uint32_t l1_4 = x20;
    const uint32_t l1_5 = x13;
    const uint32_t l1_7 = (x20 & x29) ^ 1u;
    const uint32_t l1_8 = x11 ^ 1u;
    const uint32_t l1_9 = x16 ^ 1u;
    const uint32_t l1_10 = x12 | x12;
    const uint32_t l1_11 = x28;
    const uint32_t l1_12 = x25 ^ 1u;
    const uint32_t l1_13 = (x26 & x22) ^ 1u;
    const uint32_t l1_14 = x16 | x16;
    const uint32_t l1_15 = (x13 ^ 1u) & x12;
    const uint32_t l1_16 = x25;
    const uint32_t l1_17 = (x22 ^ 1u) & x25;
    const uint32_t l1_18 = x21 & (x30 ^ 1u);
    const uint32_t l1_19 = (x29 ^ 1u) & x4;
    const uint32_t l1_20 = x10 & x11;
    const uint32_t l1_21 = x24 & (x18 ^ 1u);
    const uint32_t l1_22 = x25;
    const uint32_t l1_23 = (x8 ^ x28) ^ 1u;
    const uint32_t l1_24 = (x12 ^ 1u) | x26;
    const uint32_t l1_25 = (x24 ^ x0) ^ 1u;
    const uint32_t l1_26 = x10 | x27;
    const uint32_t l1_27 = (x23 | x31) ^ 1u;
    const uint32_t l1_28 = x0 ^ x30;
    const uint32_t l1_29 = x13 ^ 1u;
    const uint32_t l1_30 = x14 | x6;
    const uint32_t l1_31 = x23 ^ 1u;
    const uint32_t l1_32 = (x2 ^ x27) ^ 1u;
    const uint32_t l1_33 = x7;
    const uint32_t l1_34 = x15;
    const uint32_t l1_35 = x17;
    const uint32_t l1_36 = x21;
    const uint32_t l1_37 = (x21 ^ 1u) | x2;
    const uint32_t l1_38 = x10 ^ x31;
    const uint32_t l1_39 = x9 | x5;
    const uint32_t l1_40 = x6;
    const uint32_t l1_41 = (x18 & x16) ^ 1u;
    const uint32_t l1_42 = x14;
    const uint32_t l1_43 = (x14 & x17) ^ 1u;
    const uint32_t l1_45 = (x28 | x7) ^ 1u;
    const uint32_t l1_46 = x3 & (x31 ^ 1u);
    const uint32_t l1_47 = x5 & (x1 ^ 1u);
    const uint32_t l1_48 = x5 | x4;
    const uint32_t l1_49 = x27 | (x26 ^ 1u);
    const uint32_t l1_50 = x19 | (x11 ^ 1u);
    const uint32_t l1_51 = x26 | x7;
    const uint32_t l1_52 = (x19 ^ x7) ^ 1u;
    const uint32_t l1_53 = x1 & (x28 ^ 1u);
    const uint32_t l1_54 = x14 ^ 1u;
    const uint32_t l1_55 = x0 ^ 1u;
    const uint32_t l1_56 = x19;
    const uint32_t l1_57 = x22 | (x30 ^ 1u);
    const uint32_t l1_58 = (x15 ^ 1u) | x4;
    const uint32_t l1_59 = x3 ^ 1u;
    const uint32_t l1_60 = x8 ^ x31;
    const uint32_t l1_61 = x5 | x24;
    const uint32_t l1_62 = x9 ^ x29;
    const uint32_t l1_63 = x13 & x15;
    /* katman 2: 64/64 kapi kullaniliyor */
    const uint32_t l2_0 = (l1_2 & l1_59) ^ 1u;
    const uint32_t l2_1 = 1u;
    const uint32_t l2_2 = l1_61;
    const uint32_t l2_3 = l1_39 | l1_32;
    const uint32_t l2_4 = (l1_9 & l1_13) ^ 1u;
    const uint32_t l2_5 = (l1_20 & l1_13) ^ 1u;
    const uint32_t l2_6 = l1_49 ^ 1u;
    const uint32_t l2_7 = (l1_52 & l1_46) ^ 1u;
    const uint32_t l2_8 = (l1_55 ^ l1_7) ^ 1u;
    const uint32_t l2_9 = (l1_54 & l1_24) ^ 1u;
    const uint32_t l2_10 = l1_34;
    const uint32_t l2_11 = l1_22;
    const uint32_t l2_12 = l1_40 | (l1_48 ^ 1u);
    const uint32_t l2_13 = l1_5;
    const uint32_t l2_14 = (l1_48 ^ 1u) | l1_36;
    const uint32_t l2_15 = (l1_14 ^ 1u) | l1_22;
    const uint32_t l2_16 = l1_35 ^ 1u;
    const uint32_t l2_17 = l1_45 ^ l1_25;
    const uint32_t l2_18 = (l1_42 ^ 1u) | l1_21;
    const uint32_t l2_19 = l1_41;
    const uint32_t l2_20 = l1_8 ^ l1_59;
    const uint32_t l2_21 = l1_63 ^ 1u;
    const uint32_t l2_22 = l1_43;
    const uint32_t l2_23 = (l1_23 ^ 1u) | l1_45;
    const uint32_t l2_24 = (l1_1 | l1_14) ^ 1u;
    const uint32_t l2_25 = l1_4 ^ 1u;
    const uint32_t l2_26 = l1_3 ^ l1_52;
    const uint32_t l2_27 = l1_37 & (l1_47 ^ 1u);
    const uint32_t l2_28 = (l1_53 ^ l1_62) ^ 1u;
    const uint32_t l2_29 = l1_26;
    const uint32_t l2_30 = (l1_32 ^ 1u) & l1_17;
    const uint32_t l2_31 = (l1_19 ^ l1_10) ^ 1u;
    const uint32_t l2_32 = (l1_5 & l1_30) ^ 1u;
    const uint32_t l2_33 = (l1_23 | l1_63) ^ 1u;
    const uint32_t l2_34 = l1_42 ^ 1u;
    const uint32_t l2_35 = l1_18;
    const uint32_t l2_36 = l1_38 & (l1_17 ^ 1u);
    const uint32_t l2_37 = l1_34 ^ 1u;
    const uint32_t l2_38 = l1_0 ^ 1u;
    const uint32_t l2_39 = l1_53;
    const uint32_t l2_40 = l1_12 & (l1_11 ^ 1u);
    const uint32_t l2_41 = l1_51 ^ 1u;
    const uint32_t l2_42 = l1_33 ^ l1_28;
    const uint32_t l2_43 = l1_60 ^ 1u;
    const uint32_t l2_44 = l1_19 & l1_43;
    const uint32_t l2_45 = l1_29;
    const uint32_t l2_46 = (l1_16 ^ 1u) & l1_12;
    const uint32_t l2_47 = (l1_51 ^ 1u) & l1_4;
    const uint32_t l2_48 = l1_24 ^ 1u;
    const uint32_t l2_49 = (l1_39 ^ l1_49) ^ 1u;
    const uint32_t l2_50 = l1_30 & l1_56;
    const uint32_t l2_51 = (l1_8 ^ l1_57) ^ 1u;
    const uint32_t l2_52 = (l1_21 ^ 1u) & l1_36;
    const uint32_t l2_53 = l1_2 & l1_50;
    const uint32_t l2_54 = l1_10;
    const uint32_t l2_55 = l1_31 ^ l1_58;
    const uint32_t l2_56 = (l1_7 & l1_27) ^ 1u;
    const uint32_t l2_57 = (l1_57 ^ l1_61) ^ 1u;
    const uint32_t l2_58 = l1_20 ^ l1_58;
    const uint32_t l2_59 = (l1_62 | l1_15) ^ 1u;
    const uint32_t l2_60 = (l1_37 & l1_0) ^ 1u;
    const uint32_t l2_61 = l1_9 ^ 1u;
    const uint32_t l2_62 = l1_56 | (l1_60 ^ 1u);
    const uint32_t l2_63 = (l1_3 ^ 1u) & l1_28;
    s[0] = (int)(l2_0 + l2_1 + l2_2 + l2_3 + l2_4 + l2_5 + l2_6 + l2_7 + l2_8 + l2_9 + l2_10 + l2_11 + l2_12 + l2_13 + l2_14 + l2_15);
    s[1] = (int)(l2_16 + l2_17 + l2_18 + l2_19 + l2_20 + l2_21 + l2_22 + l2_23 + l2_24 + l2_25 + l2_26 + l2_27 + l2_28 + l2_29 + l2_30 + l2_31);
    s[2] = (int)(l2_32 + l2_33 + l2_34 + l2_35 + l2_36 + l2_37 + l2_38 + l2_39 + l2_40 + l2_41 + l2_42 + l2_43 + l2_44 + l2_45 + l2_46 + l2_47);
    s[3] = (int)(l2_48 + l2_49 + l2_50 + l2_51 + l2_52 + l2_53 + l2_54 + l2_55 + l2_56 + l2_57 + l2_58 + l2_59 + l2_60 + l2_61 + l2_62 + l2_63);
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
