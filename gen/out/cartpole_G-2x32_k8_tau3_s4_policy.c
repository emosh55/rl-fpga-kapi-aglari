/* Otomatik uretildi: gen/gen_c.py (commit 2204cdc). Elle degistirmeyin. */
#include "cartpole_G-2x32_k8_tau3_s4_policy.h"
#include "thermo.h"

const float policy_thresholds[POLICY_D * POLICY_K] = {
    -0.332352012f, -0.314996451f, -0.304544926f, -0.296001554f, -0.285118222f, -0.265371442f, -0.227362305f, -0.146514878f,
    -0.202326208f, -0.169746876f, -0.142871723f, -0.0256786291f, 0.00233064429f, 0.025394015f, 0.0449080952f, 0.18274036f,
    -0.00501829106f, -0.00302577997f, -0.00140272314f, 0.000155978501f, 0.00171831984f, 0.00324284378f, 0.00479371473f, 0.00719696237f,
    -0.291617692f, -0.170825273f, -0.055400271f, -0.0264634751f, 0.00347770494f, 0.0620712936f, 0.219642743f, 0.271032959f,
};

void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A])
{
    /* giris bitleri: 30/32 kullaniliyor (madde 2: i. bit = in[i/32] >> i%32) */
    const uint32_t x0 = (in[0] >> 0) & 1u;
    const uint32_t x1 = (in[0] >> 1) & 1u;
    const uint32_t x2 = (in[0] >> 2) & 1u;
    const uint32_t x3 = (in[0] >> 3) & 1u;
    const uint32_t x4 = (in[0] >> 4) & 1u;
    const uint32_t x5 = (in[0] >> 5) & 1u;
    const uint32_t x6 = (in[0] >> 6) & 1u;
    const uint32_t x7 = (in[0] >> 7) & 1u;
    const uint32_t x9 = (in[0] >> 9) & 1u;
    const uint32_t x10 = (in[0] >> 10) & 1u;
    const uint32_t x11 = (in[0] >> 11) & 1u;
    const uint32_t x12 = (in[0] >> 12) & 1u;
    const uint32_t x13 = (in[0] >> 13) & 1u;
    const uint32_t x14 = (in[0] >> 14) & 1u;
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
    /* katman 1: 31/32 kapi kullaniliyor */
    const uint32_t l1_0 = x3 | (x14 ^ 1u);
    const uint32_t l1_1 = x7 ^ 1u;
    const uint32_t l1_2 = x30;
    const uint32_t l1_3 = x9 | x12;
    const uint32_t l1_4 = x29 | x31;
    const uint32_t l1_5 = x0;
    const uint32_t l1_7 = x2 ^ 1u;
    const uint32_t l1_8 = x4 ^ x11;
    const uint32_t l1_9 = x19 & x20;
    const uint32_t l1_10 = (x18 ^ 1u) & x6;
    const uint32_t l1_11 = x17 ^ 1u;
    const uint32_t l1_12 = x26;
    const uint32_t l1_13 = x30 ^ 1u;
    const uint32_t l1_14 = x25;
    const uint32_t l1_15 = x6 ^ 1u;
    const uint32_t l1_16 = x13;
    const uint32_t l1_17 = x27 ^ 1u;
    const uint32_t l1_18 = x28;
    const uint32_t l1_19 = (x29 & x2) ^ 1u;
    const uint32_t l1_20 = x22 ^ 1u;
    const uint32_t l1_21 = x26 ^ 1u;
    const uint32_t l1_22 = x5;
    const uint32_t l1_23 = (x0 ^ x9) ^ 1u;
    const uint32_t l1_24 = x24 ^ 1u;
    const uint32_t l1_25 = x21 & x25;
    const uint32_t l1_26 = x27;
    const uint32_t l1_27 = x31 ^ 1u;
    const uint32_t l1_28 = (x13 ^ 1u) & x1;
    const uint32_t l1_29 = x10 ^ x16;
    const uint32_t l1_30 = (x14 ^ x16) ^ 1u;
    const uint32_t l1_31 = (x23 & x3) ^ 1u;
    /* katman 2: 32/32 kapi kullaniliyor */
    const uint32_t l2_0 = l1_19;
    const uint32_t l2_1 = (l1_12 & l1_18) ^ 1u;
    const uint32_t l2_2 = l1_27;
    const uint32_t l2_3 = l1_24 & l1_31;
    const uint32_t l2_4 = l1_20 ^ l1_29;
    const uint32_t l2_5 = l1_7 | l1_24;
    const uint32_t l2_6 = l1_13;
    const uint32_t l2_7 = (l1_3 & l1_18) ^ 1u;
    const uint32_t l2_8 = (l1_16 | l1_4) ^ 1u;
    const uint32_t l2_9 = l1_1 & l1_21;
    const uint32_t l2_10 = l1_30 | (l1_7 ^ 1u);
    const uint32_t l2_11 = l1_2 ^ 1u;
    const uint32_t l2_12 = l1_21;
    const uint32_t l2_13 = (l1_20 ^ 1u) | l1_11;
    const uint32_t l2_14 = l1_14 ^ 1u;
    const uint32_t l2_15 = l1_5 ^ 1u;
    const uint32_t l2_16 = l1_23 ^ l1_15;
    const uint32_t l2_17 = l1_17 ^ 1u;
    const uint32_t l2_18 = l1_26 | l1_26;
    const uint32_t l2_19 = l1_3;
    const uint32_t l2_20 = (l1_27 ^ 1u) | l1_25;
    const uint32_t l2_21 = (l1_10 | l1_19) ^ 1u;
    const uint32_t l2_22 = l1_28 ^ l1_22;
    const uint32_t l2_23 = (l1_13 ^ 1u) | l1_2;
    const uint32_t l2_24 = l1_4;
    const uint32_t l2_25 = (l1_8 | l1_9) ^ 1u;
    const uint32_t l2_26 = l1_0 & l1_12;
    const uint32_t l2_27 = l1_14;
    const uint32_t l2_28 = l1_25;
    const uint32_t l2_29 = (l1_23 ^ 1u) | l1_16;
    const uint32_t l2_30 = l1_0 & l1_5;
    const uint32_t l2_31 = (l1_11 ^ 1u) & l1_22;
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
