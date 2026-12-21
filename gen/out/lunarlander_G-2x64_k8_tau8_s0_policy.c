/* Otomatik uretildi: gen/gen_c.py (commit 2204cdc). Elle degistirmeyin. */
#include "lunarlander_G-2x64_k8_tau8_s0_policy.h"
#include "thermo.h"

const float policy_thresholds[POLICY_D * POLICY_K] = {
    -0.227634147f, -0.145511717f, -0.0823935494f, -0.0289470777f, 0.0216778442f, 0.0698820129f, 0.112952232f, 0.190809935f,
    -0.006955666f, -0.000986725441f, 0.0878768787f, 0.26973784f, 0.46823886f, 0.685809076f, 0.925313234f, 1.19236493f,
    -0.17377615f, -0.0762505457f, -0.0207952987f, -4.85661076e-07f, 0.00658098189f, 0.0465695597f, 0.107424244f, 0.188461885f,
    -0.330057442f, -0.297550738f, -0.270082623f, -0.246502802f, -0.225016832f, -0.195824713f, -4.99367616e-06f, 0.000140640419f,
    -0.111492299f, -0.0503995754f, -0.0227827355f, -0.0049066525f, 0.000789461483f, 0.0129347388f, 0.0379284024f, 0.0944883451f,
    -0.0631221682f, -0.0323180892f, -0.0116331158f, -1.40712182e-05f, 0.000449813379f, 0.0134762954f, 0.031294018f, 0.0591510981f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f,
};

void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A])
{
    /* giris bitleri: 61/64 kullaniliyor (madde 2: i. bit = in[i/32] >> i%32) */
    const uint32_t x0 = (in[0] >> 0) & 1u;
    const uint32_t x1 = (in[0] >> 1) & 1u;
    const uint32_t x2 = (in[0] >> 2) & 1u;
    const uint32_t x3 = (in[0] >> 3) & 1u;
    const uint32_t x4 = (in[0] >> 4) & 1u;
    const uint32_t x6 = (in[0] >> 6) & 1u;
    const uint32_t x7 = (in[0] >> 7) & 1u;
    const uint32_t x8 = (in[0] >> 8) & 1u;
    const uint32_t x9 = (in[0] >> 9) & 1u;
    const uint32_t x10 = (in[0] >> 10) & 1u;
    const uint32_t x11 = (in[0] >> 11) & 1u;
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
    const uint32_t x48 = (in[1] >> 16) & 1u;
    const uint32_t x49 = (in[1] >> 17) & 1u;
    const uint32_t x50 = (in[1] >> 18) & 1u;
    const uint32_t x51 = (in[1] >> 19) & 1u;
    const uint32_t x52 = (in[1] >> 20) & 1u;
    const uint32_t x53 = (in[1] >> 21) & 1u;
    const uint32_t x54 = (in[1] >> 22) & 1u;
    const uint32_t x55 = (in[1] >> 23) & 1u;
    const uint32_t x56 = (in[1] >> 24) & 1u;
    const uint32_t x57 = (in[1] >> 25) & 1u;
    const uint32_t x58 = (in[1] >> 26) & 1u;
    const uint32_t x59 = (in[1] >> 27) & 1u;
    const uint32_t x60 = (in[1] >> 28) & 1u;
    const uint32_t x61 = (in[1] >> 29) & 1u;
    const uint32_t x62 = (in[1] >> 30) & 1u;
    const uint32_t x63 = (in[1] >> 31) & 1u;
    /* katman 1: 63/64 kapi kullaniliyor */
    const uint32_t l1_0 = x26;
    const uint32_t l1_1 = x3 & (x63 ^ 1u);
    const uint32_t l1_2 = x27 ^ 1u;
    const uint32_t l1_3 = x38;
    const uint32_t l1_4 = (x56 | x42) ^ 1u;
    const uint32_t l1_5 = x43 | (x18 ^ 1u);
    const uint32_t l1_6 = (x59 | x48) ^ 1u;
    const uint32_t l1_7 = (x56 ^ x21) ^ 1u;
    const uint32_t l1_8 = (x61 & x41) ^ 1u;
    const uint32_t l1_9 = (x54 | x34) ^ 1u;
    const uint32_t l1_10 = x0 & x22;
    const uint32_t l1_11 = (x17 ^ 1u) | x52;
    const uint32_t l1_12 = x44 | x11;
    const uint32_t l1_13 = (x60 ^ x39) ^ 1u;
    const uint32_t l1_14 = x10 ^ 1u;
    const uint32_t l1_15 = x28 ^ 1u;
    const uint32_t l1_16 = x6;
    const uint32_t l1_17 = x46 ^ 1u;
    const uint32_t l1_18 = x31 ^ 1u;
    const uint32_t l1_19 = x29;
    const uint32_t l1_20 = 0u;
    const uint32_t l1_21 = x53 ^ x13;
    const uint32_t l1_22 = x25 ^ 1u;
    const uint32_t l1_23 = x52;
    const uint32_t l1_24 = x60 ^ 1u;
    const uint32_t l1_25 = x23;
    const uint32_t l1_26 = x30;
    const uint32_t l1_27 = (x36 | x32) ^ 1u;
    const uint32_t l1_28 = x6 ^ x62;
    const uint32_t l1_29 = x9;
    const uint32_t l1_30 = x24;
    const uint32_t l1_31 = (x30 ^ 1u) & x3;
    const uint32_t l1_32 = x49;
    const uint32_t l1_33 = (x51 | x11) ^ 1u;
    const uint32_t l1_34 = (x50 ^ 1u) | x7;
    const uint32_t l1_35 = x55 | x45;
    const uint32_t l1_36 = (x31 | x37) ^ 1u;
    const uint32_t l1_37 = (x1 & x18) ^ 1u;
    const uint32_t l1_38 = x37 & x40;
    const uint32_t l1_39 = (x9 & x8) ^ 1u;
    const uint32_t l1_40 = x1 ^ 1u;
    const uint32_t l1_41 = (x13 | x54) ^ 1u;
    const uint32_t l1_42 = x14;
    const uint32_t l1_43 = x19 | (x45 ^ 1u);
    const uint32_t l1_44 = x33;
    const uint32_t l1_45 = x2 & x51;
    const uint32_t l1_46 = 0u;
    const uint32_t l1_47 = x8 & (x34 ^ 1u);
    const uint32_t l1_48 = (x57 ^ 1u) & x20;
    const uint32_t l1_49 = (x49 ^ x15) ^ 1u;
    const uint32_t l1_51 = (x15 & x16) ^ 1u;
    const uint32_t l1_52 = x35 | (x16 ^ 1u);
    const uint32_t l1_53 = x48;
    const uint32_t l1_54 = (x14 | x42) ^ 1u;
    const uint32_t l1_55 = x23 | (x36 ^ 1u);
    const uint32_t l1_56 = x29 ^ 1u;
    const uint32_t l1_57 = x46 & x38;
    const uint32_t l1_58 = x4 & (x58 ^ 1u);
    const uint32_t l1_59 = x25 ^ 1u;
    const uint32_t l1_60 = x50 | (x40 ^ 1u);
    const uint32_t l1_61 = x57 | (x61 ^ 1u);
    const uint32_t l1_62 = x63 | x21;
    const uint32_t l1_63 = x28 ^ 1u;
    /* katman 2: 64/64 kapi kullaniliyor */
    const uint32_t l2_0 = l1_21;
    const uint32_t l2_1 = l1_57 ^ 1u;
    const uint32_t l2_2 = (l1_18 & l1_12) ^ 1u;
    const uint32_t l2_3 = l1_34 ^ 1u;
    const uint32_t l2_4 = (l1_62 ^ l1_47) ^ 1u;
    const uint32_t l2_5 = (l1_29 & l1_54) ^ 1u;
    const uint32_t l2_6 = l1_63 ^ 1u;
    const uint32_t l2_7 = l1_63 ^ 1u;
    const uint32_t l2_8 = (l1_34 & l1_51) ^ 1u;
    const uint32_t l2_9 = l1_53;
    const uint32_t l2_10 = l1_19 | l1_19;
    const uint32_t l2_11 = l1_26 & l1_26;
    const uint32_t l2_12 = (l1_18 & l1_1) ^ 1u;
    const uint32_t l2_13 = l1_20 ^ 1u;
    const uint32_t l2_14 = l1_33 ^ 1u;
    const uint32_t l2_15 = l1_14 | (l1_5 ^ 1u);
    const uint32_t l2_16 = l1_44 ^ 1u;
    const uint32_t l2_17 = (l1_57 ^ 1u) & l1_59;
    const uint32_t l2_18 = l1_60 & l1_36;
    const uint32_t l2_19 = l1_8 & l1_10;
    const uint32_t l2_20 = (l1_61 ^ 1u) | l1_27;
    const uint32_t l2_21 = l1_5 ^ 1u;
    const uint32_t l2_22 = l1_37 ^ 1u;
    const uint32_t l2_23 = l1_25;
    const uint32_t l2_24 = (l1_39 ^ l1_7) ^ 1u;
    const uint32_t l2_25 = l1_11 ^ 1u;
    const uint32_t l2_26 = l1_16;
    const uint32_t l2_27 = l1_55;
    const uint32_t l2_28 = l1_31;
    const uint32_t l2_29 = (l1_30 ^ 1u) | l1_49;
    const uint32_t l2_30 = l1_13 & l1_43;
    const uint32_t l2_31 = l1_27 | (l1_52 ^ 1u);
    const uint32_t l2_32 = (l1_24 ^ l1_41) ^ 1u;
    const uint32_t l2_33 = l1_22 & (l1_39 ^ 1u);
    const uint32_t l2_34 = l1_56 | (l1_0 ^ 1u);
    const uint32_t l2_35 = l1_2;
    const uint32_t l2_36 = (l1_12 ^ 1u) & l1_4;
    const uint32_t l2_37 = l1_58 ^ l1_62;
    const uint32_t l2_38 = (l1_42 ^ 1u) & l1_31;
    const uint32_t l2_39 = l1_0 ^ 1u;
    const uint32_t l2_40 = l1_48 & (l1_9 ^ 1u);
    const uint32_t l2_41 = l1_51 & (l1_60 ^ 1u);
    const uint32_t l2_42 = l1_35 & (l1_45 ^ 1u);
    const uint32_t l2_43 = l1_6 & l1_6;
    const uint32_t l2_44 = l1_59;
    const uint32_t l2_45 = l1_15 & (l1_20 ^ 1u);
    const uint32_t l2_46 = l1_47 & l1_46;
    const uint32_t l2_47 = l1_30 ^ 1u;
    const uint32_t l2_48 = l1_1 ^ 1u;
    const uint32_t l2_49 = l1_38 & (l1_58 ^ 1u);
    const uint32_t l2_50 = l1_37 | l1_7;
    const uint32_t l2_51 = (l1_16 ^ 1u) | l1_42;
    const uint32_t l2_52 = (l1_17 ^ 1u) | l1_40;
    const uint32_t l2_53 = (l1_41 ^ 1u) & l1_56;
    const uint32_t l2_54 = l1_40;
    const uint32_t l2_55 = l1_32 ^ 1u;
    const uint32_t l2_56 = (l1_25 | l1_55) ^ 1u;
    const uint32_t l2_57 = l1_3;
    const uint32_t l2_58 = (l1_23 ^ l1_13) ^ 1u;
    const uint32_t l2_59 = (l1_9 | l1_48) ^ 1u;
    const uint32_t l2_60 = (l1_15 | l1_28) ^ 1u;
    const uint32_t l2_61 = (l1_45 | l1_4) ^ 1u;
    const uint32_t l2_62 = l1_3;
    const uint32_t l2_63 = l1_24;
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
