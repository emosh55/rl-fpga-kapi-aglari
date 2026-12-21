/* Otomatik uretildi: gen/gen_c.py (commit 2204cdc). Elle degistirmeyin. */
#include "acrobot_G-2x48_k8_tau2_s1_policy.h"
#include "thermo.h"

const float policy_thresholds[POLICY_D * POLICY_K] = {
    -0.0634074882f, 0.241677135f, 0.492959321f, 0.695094287f, 0.834358215f, 0.936754525f, 0.978802562f, 0.996054709f,
    -0.955672503f, -0.697558284f, -0.336971968f, -0.0856559128f, 0.0892282799f, 0.343959868f, 0.699649334f, 0.958587646f,
    -0.911991715f, -0.606842279f, -0.152361304f, 0.289385289f, 0.533635259f, 0.745393872f, 0.886467457f, 0.976243436f,
    -0.927915812f, -0.735698819f, -0.460808009f, -0.148262471f, 0.134101346f, 0.4437778f, 0.718822002f, 0.926301658f,
    -3.02928376f, -1.81236172f, -0.806759357f, -0.263859391f, 0.288620621f, 0.835643232f, 1.84912145f, 3.06757498f,
    -4.1342144f, -2.50065303f, -1.21730673f, -0.408280611f, 0.551831722f, 1.5618118f, 2.66807795f, 4.3548317f,
};

void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A])
{
    /* giris bitleri: 47/48 kullaniliyor (madde 2: i. bit = in[i/32] >> i%32) */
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
    const uint32_t x29 = (in[0] >> 29) & 1u;
    const uint32_t x30 = (in[0] >> 30) & 1u;
    const uint32_t x31 = (in[0] >> 31) & 1u;
    const uint32_t x32 = (in[1] >> 0) & 1u;
    const uint32_t x33 = (in[1] >> 1) & 1u;
    const uint32_t x34 = (in[1] >> 2) & 1u;
    const uint32_t x35 = (in[1] >> 3) & 1u;
    const uint32_t x36 = (in[1] >> 4) & 1u;
    const uint32_t x37 = (in[1] >> 5) & 1u;
    const uint32_t x38 = (in[1] >> 6) & 1u;
    const uint32_t x39 = (in[1] >> 7) & 1u;
    const uint32_t x40 = (in[1] >> 8) & 1u;
    const uint32_t x41 = (in[1] >> 9) & 1u;
    const uint32_t x42 = (in[1] >> 10) & 1u;
    const uint32_t x43 = (in[1] >> 11) & 1u;
    const uint32_t x44 = (in[1] >> 12) & 1u;
    const uint32_t x45 = (in[1] >> 13) & 1u;
    const uint32_t x46 = (in[1] >> 14) & 1u;
    const uint32_t x47 = (in[1] >> 15) & 1u;
    /* katman 1: 47/48 kapi kullaniliyor */
    const uint32_t l1_0 = (x12 ^ 1u) | x42;
    const uint32_t l1_1 = x42;
    const uint32_t l1_2 = x45;
    const uint32_t l1_3 = x7 | (x2 ^ 1u);
    const uint32_t l1_4 = x30;
    const uint32_t l1_5 = x47;
    const uint32_t l1_6 = x43 & (x31 ^ 1u);
    const uint32_t l1_7 = x41 & (x16 ^ 1u);
    const uint32_t l1_8 = x45 ^ 1u;
    const uint32_t l1_9 = x22 | (x23 ^ 1u);
    const uint32_t l1_10 = x43;
    const uint32_t l1_11 = x38;
    const uint32_t l1_12 = x46;
    const uint32_t l1_14 = x15 & (x30 ^ 1u);
    const uint32_t l1_15 = (x37 ^ 1u) | x36;
    const uint32_t l1_16 = (x5 ^ x17) ^ 1u;
    const uint32_t l1_17 = (x26 | x0) ^ 1u;
    const uint32_t l1_18 = x32 ^ 1u;
    const uint32_t l1_19 = x47;
    const uint32_t l1_20 = x8;
    const uint32_t l1_21 = 1u;
    const uint32_t l1_22 = x37 ^ 1u;
    const uint32_t l1_23 = x44 | x39;
    const uint32_t l1_24 = x41 & x9;
    const uint32_t l1_25 = x44;
    const uint32_t l1_26 = (x18 ^ 1u) & x24;
    const uint32_t l1_27 = (x34 | x39) ^ 1u;
    const uint32_t l1_28 = x18 | x3;
    const uint32_t l1_29 = x14 ^ 1u;
    const uint32_t l1_30 = x16 & (x34 ^ 1u);
    const uint32_t l1_31 = x40 ^ 1u;
    const uint32_t l1_32 = x10 | x20;
    const uint32_t l1_33 = x35 & x10;
    const uint32_t l1_34 = x1 | (x4 ^ 1u);
    const uint32_t l1_35 = x35;
    const uint32_t l1_36 = x12 | (x27 ^ 1u);
    const uint32_t l1_37 = x2 ^ x25;
    const uint32_t l1_38 = x36;
    const uint32_t l1_39 = x8;
    const uint32_t l1_40 = (x11 | x46) ^ 1u;
    const uint32_t l1_41 = x21 | (x21 ^ 1u);
    const uint32_t l1_42 = (x19 ^ 1u) & x33;
    const uint32_t l1_43 = x29 ^ x25;
    const uint32_t l1_44 = x6 | x13;
    const uint32_t l1_45 = x40 ^ 1u;
    const uint32_t l1_46 = x33 & x24;
    const uint32_t l1_47 = (x4 ^ x9) ^ 1u;
    /* katman 2: 48/48 kapi kullaniliyor */
    const uint32_t l2_0 = l1_18 ^ 1u;
    const uint32_t l2_1 = l1_19 ^ 1u;
    const uint32_t l2_2 = l1_33 ^ l1_42;
    const uint32_t l2_3 = l1_8;
    const uint32_t l2_4 = l1_44 ^ 1u;
    const uint32_t l2_5 = l1_2 ^ 1u;
    const uint32_t l2_6 = l1_38;
    const uint32_t l2_7 = l1_12 ^ 1u;
    const uint32_t l2_8 = (l1_30 | l1_6) ^ 1u;
    const uint32_t l2_9 = l1_11;
    const uint32_t l2_10 = (l1_9 & l1_37) ^ 1u;
    const uint32_t l2_11 = (l1_1 & l1_32) ^ 1u;
    const uint32_t l2_12 = l1_31;
    const uint32_t l2_13 = (l1_25 | l1_14) ^ 1u;
    const uint32_t l2_14 = (l1_3 ^ l1_47) ^ 1u;
    const uint32_t l2_15 = l1_45 | l1_29;
    const uint32_t l2_16 = l1_41 ^ 1u;
    const uint32_t l2_17 = l1_9 ^ 1u;
    const uint32_t l2_18 = (l1_38 ^ 1u) & l1_8;
    const uint32_t l2_19 = (l1_33 | l1_0) ^ 1u;
    const uint32_t l2_20 = 0u;
    const uint32_t l2_21 = (l1_47 ^ 1u) & l1_43;
    const uint32_t l2_22 = l1_26 & (l1_37 ^ 1u);
    const uint32_t l2_23 = l1_15 ^ 1u;
    const uint32_t l2_24 = 0u;
    const uint32_t l2_25 = l1_16 & (l1_23 ^ 1u);
    const uint32_t l2_26 = (l1_23 | l1_21) ^ 1u;
    const uint32_t l2_27 = 0u;
    const uint32_t l2_28 = l1_15 ^ 1u;
    const uint32_t l2_29 = (l1_34 ^ 1u) & l1_11;
    const uint32_t l2_30 = l1_46 ^ 1u;
    const uint32_t l2_31 = 0u;
    const uint32_t l2_32 = l1_31 ^ 1u;
    const uint32_t l2_33 = l1_20;
    const uint32_t l2_34 = l1_27 | (l1_28 ^ 1u);
    const uint32_t l2_35 = l1_27 | (l1_46 ^ 1u);
    const uint32_t l2_36 = (l1_40 ^ 1u) & l1_1;
    const uint32_t l2_37 = l1_19 | l1_24;
    const uint32_t l2_38 = l1_16 ^ l1_4;
    const uint32_t l2_39 = l1_36;
    const uint32_t l2_40 = l1_39;
    const uint32_t l2_41 = (l1_35 ^ 1u) | l1_5;
    const uint32_t l2_42 = l1_10;
    const uint32_t l2_43 = l1_7 ^ l1_25;
    const uint32_t l2_44 = l1_22 ^ l1_17;
    const uint32_t l2_45 = l1_29 ^ 1u;
    const uint32_t l2_46 = l1_2 | l1_14;
    const uint32_t l2_47 = (l1_45 | l1_4) ^ 1u;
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
