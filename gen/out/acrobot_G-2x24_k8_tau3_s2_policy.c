/* Otomatik uretildi: gen/gen_c.py (commit 2204cdc). Elle degistirmeyin. */
#include "acrobot_G-2x24_k8_tau3_s2_policy.h"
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
    /* giris bitleri: 29/48 kullaniliyor (madde 2: i. bit = in[i/32] >> i%32) */
    const uint32_t x0 = (in[0] >> 0) & 1u;
    const uint32_t x4 = (in[0] >> 4) & 1u;
    const uint32_t x5 = (in[0] >> 5) & 1u;
    const uint32_t x7 = (in[0] >> 7) & 1u;
    const uint32_t x9 = (in[0] >> 9) & 1u;
    const uint32_t x11 = (in[0] >> 11) & 1u;
    const uint32_t x13 = (in[0] >> 13) & 1u;
    const uint32_t x15 = (in[0] >> 15) & 1u;
    const uint32_t x17 = (in[0] >> 17) & 1u;
    const uint32_t x24 = (in[0] >> 24) & 1u;
    const uint32_t x25 = (in[0] >> 25) & 1u;
    const uint32_t x26 = (in[0] >> 26) & 1u;
    const uint32_t x29 = (in[0] >> 29) & 1u;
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
    /* katman 1: 22/24 kapi kullaniliyor */
    const uint32_t l1_0 = 1u;
    const uint32_t l1_1 = x24 ^ 1u;
    const uint32_t l1_2 = x11 | (x36 ^ 1u);
    const uint32_t l1_3 = (x4 & x29) ^ 1u;
    const uint32_t l1_4 = 1u;
    const uint32_t l1_5 = 0u;
    const uint32_t l1_7 = 0u;
    const uint32_t l1_8 = x44;
    const uint32_t l1_9 = x33;
    const uint32_t l1_10 = x17 | x25;
    const uint32_t l1_11 = x15;
    const uint32_t l1_12 = (x9 ^ 1u) & x0;
    const uint32_t l1_13 = x43;
    const uint32_t l1_14 = x46;
    const uint32_t l1_16 = (x38 ^ 1u) & x42;
    const uint32_t l1_17 = x40 ^ 1u;
    const uint32_t l1_18 = x5 | (x7 ^ 1u);
    const uint32_t l1_19 = x32 & x34;
    const uint32_t l1_20 = (x35 ^ 1u) | x45;
    const uint32_t l1_21 = x37 | (x41 ^ 1u);
    const uint32_t l1_22 = x31 | x39;
    const uint32_t l1_23 = x26 & (x13 ^ 1u);
    /* katman 2: 24/24 kapi kullaniliyor */
    const uint32_t l2_0 = (l1_11 ^ 1u) & l1_9;
    const uint32_t l2_1 = (l1_2 & l1_8) ^ 1u;
    const uint32_t l2_2 = (l1_14 ^ 1u) & l1_10;
    const uint32_t l2_3 = (l1_11 ^ 1u) & l1_19;
    const uint32_t l2_4 = (l1_3 ^ 1u) | l1_22;
    const uint32_t l2_5 = l1_1 ^ 1u;
    const uint32_t l2_6 = l1_10 & (l1_16 ^ 1u);
    const uint32_t l2_7 = l1_22 | (l1_3 ^ 1u);
    const uint32_t l2_8 = (l1_18 & l1_0) ^ 1u;
    const uint32_t l2_9 = 0u;
    const uint32_t l2_10 = l1_5;
    const uint32_t l2_11 = l1_5 & l1_1;
    const uint32_t l2_12 = l1_7;
    const uint32_t l2_13 = (l1_4 ^ 1u) & l1_20;
    const uint32_t l2_14 = l1_0 ^ 1u;
    const uint32_t l2_15 = l1_17 & (l1_19 ^ 1u);
    const uint32_t l2_16 = l1_20;
    const uint32_t l2_17 = l1_7 | (l1_17 ^ 1u);
    const uint32_t l2_18 = (l1_23 & l1_12) ^ 1u;
    const uint32_t l2_19 = l1_14;
    const uint32_t l2_20 = l1_21 ^ 1u;
    const uint32_t l2_21 = (l1_23 & l1_9) ^ 1u;
    const uint32_t l2_22 = l1_21 ^ 1u;
    const uint32_t l2_23 = l1_13;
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
