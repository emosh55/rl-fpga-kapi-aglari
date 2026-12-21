/* Otomatik uretildi: gen/gen_c.py (commit d0012b0). Elle degistirmeyin. */
#include "cartpole_G-2x32_k16_tau2_s1_policy.h"
#include "thermo.h"

const float policy_thresholds[POLICY_D * POLICY_K] = {
    -0.344268948f, -0.330797851f, -0.320521623f, -0.313625723f, -0.307961434f, -0.30305475f, -0.298671514f, -0.293613106f, -0.287993908f, -0.280632198f, -0.269839078f, -0.255017251f, -0.233364686f, -0.201604456f, -0.153594717f, -0.0450571552f,
    -0.230704397f, -0.19902575f, -0.185523033f, -0.167434976f, -0.153423145f, -0.0532517172f, -0.0349940546f, -0.0193136632f, -0.0020761441f, 0.00583031168f, 0.0208049323f, 0.0317386203f, 0.0428656004f, 0.145814538f, 0.175620556f, 0.205123678f,
    -0.0071925479f, -0.00487268344f, -0.00375767634f, -0.00282612839f, -0.00196148758f, -0.00113293622f, -0.000313941069f, 0.000504778058f, 0.00136023806f, 0.00217468967f, 0.00296850642f, 0.00376605964f, 0.00459638564f, 0.00555518689f, 0.00697123818f, 0.0119017437f,
    -0.323138177f, -0.287823379f, -0.237688988f, -0.149700075f, -0.069810845f, -0.0509640649f, -0.0371428244f, -0.0180530734f, -0.00402470771f, 0.0184843335f, 0.0485977568f, 0.10990648f, 0.208468229f, 0.241277948f, 0.266770065f, 0.296273351f,
};

void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A])
{
    /* giris bitleri: 51/64 kullaniliyor (madde 2: i. bit = in[i/32] >> i%32) */
    const uint32_t x0 = (in[0] >> 0) & 1u;
    const uint32_t x1 = (in[0] >> 1) & 1u;
    const uint32_t x2 = (in[0] >> 2) & 1u;
    const uint32_t x4 = (in[0] >> 4) & 1u;
    const uint32_t x5 = (in[0] >> 5) & 1u;
    const uint32_t x6 = (in[0] >> 6) & 1u;
    const uint32_t x7 = (in[0] >> 7) & 1u;
    const uint32_t x8 = (in[0] >> 8) & 1u;
    const uint32_t x9 = (in[0] >> 9) & 1u;
    const uint32_t x10 = (in[0] >> 10) & 1u;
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
    const uint32_t x23 = (in[0] >> 23) & 1u;
    const uint32_t x26 = (in[0] >> 26) & 1u;
    const uint32_t x27 = (in[0] >> 27) & 1u;
    const uint32_t x28 = (in[0] >> 28) & 1u;
    const uint32_t x29 = (in[0] >> 29) & 1u;
    const uint32_t x30 = (in[0] >> 30) & 1u;
    const uint32_t x33 = (in[1] >> 1) & 1u;
    const uint32_t x34 = (in[1] >> 2) & 1u;
    const uint32_t x36 = (in[1] >> 4) & 1u;
    const uint32_t x37 = (in[1] >> 5) & 1u;
    const uint32_t x38 = (in[1] >> 6) & 1u;
    const uint32_t x40 = (in[1] >> 8) & 1u;
    const uint32_t x42 = (in[1] >> 10) & 1u;
    const uint32_t x43 = (in[1] >> 11) & 1u;
    const uint32_t x45 = (in[1] >> 13) & 1u;
    const uint32_t x46 = (in[1] >> 14) & 1u;
    const uint32_t x47 = (in[1] >> 15) & 1u;
    const uint32_t x49 = (in[1] >> 17) & 1u;
    const uint32_t x50 = (in[1] >> 18) & 1u;
    const uint32_t x51 = (in[1] >> 19) & 1u;
    const uint32_t x52 = (in[1] >> 20) & 1u;
    const uint32_t x53 = (in[1] >> 21) & 1u;
    const uint32_t x54 = (in[1] >> 22) & 1u;
    const uint32_t x55 = (in[1] >> 23) & 1u;
    const uint32_t x57 = (in[1] >> 25) & 1u;
    const uint32_t x58 = (in[1] >> 26) & 1u;
    const uint32_t x59 = (in[1] >> 27) & 1u;
    const uint32_t x60 = (in[1] >> 28) & 1u;
    const uint32_t x61 = (in[1] >> 29) & 1u;
    const uint32_t x62 = (in[1] >> 30) & 1u;
    const uint32_t x63 = (in[1] >> 31) & 1u;
    /* katman 1: 32/32 kapi kullaniliyor */
    const uint32_t l1_0 = (x6 & x5) ^ 1u;
    const uint32_t l1_1 = (x43 ^ 1u) & x14;
    const uint32_t l1_2 = x13 ^ 1u;
    const uint32_t l1_3 = (x8 | x27) ^ 1u;
    const uint32_t l1_4 = (x10 & x26) ^ 1u;
    const uint32_t l1_5 = x60 ^ 1u;
    const uint32_t l1_6 = x17 ^ 1u;
    const uint32_t l1_7 = (x15 & x9) ^ 1u;
    const uint32_t l1_8 = x37;
    const uint32_t l1_9 = 1u;
    const uint32_t l1_10 = (x42 ^ 1u) & x21;
    const uint32_t l1_11 = x0 | x1;
    const uint32_t l1_12 = (x34 | x40) ^ 1u;
    const uint32_t l1_13 = x33;
    const uint32_t l1_14 = 0u;
    const uint32_t l1_15 = (x16 & x57) ^ 1u;
    const uint32_t l1_16 = x29;
    const uint32_t l1_17 = x46 & (x55 ^ 1u);
    const uint32_t l1_18 = x62 ^ 1u;
    const uint32_t l1_19 = (x58 | x63) ^ 1u;
    const uint32_t l1_20 = x38 | x36;
    const uint32_t l1_21 = x30 & (x45 ^ 1u);
    const uint32_t l1_22 = (x19 & x18) ^ 1u;
    const uint32_t l1_23 = x7 | (x28 ^ 1u);
    const uint32_t l1_24 = (x12 & x23) ^ 1u;
    const uint32_t l1_25 = x52 & x49;
    const uint32_t l1_26 = x59;
    const uint32_t l1_27 = (x50 | x61) ^ 1u;
    const uint32_t l1_28 = x51 ^ 1u;
    const uint32_t l1_29 = (x47 ^ 1u) & x20;
    const uint32_t l1_30 = x2 | (x4 ^ 1u);
    const uint32_t l1_31 = (x53 | x54) ^ 1u;
    /* katman 2: 32/32 kapi kullaniliyor */
    const uint32_t l2_0 = (l1_20 | l1_11) ^ 1u;
    const uint32_t l2_1 = l1_24 & (l1_3 ^ 1u);
    const uint32_t l2_2 = l1_7 ^ l1_22;
    const uint32_t l2_3 = l1_30 & (l1_20 ^ 1u);
    const uint32_t l2_4 = (l1_0 | l1_12) ^ 1u;
    const uint32_t l2_5 = l1_1 | l1_17;
    const uint32_t l2_6 = l1_5;
    const uint32_t l2_7 = l1_5;
    const uint32_t l2_8 = l1_26 ^ 1u;
    const uint32_t l2_9 = (l1_16 ^ l1_9) ^ 1u;
    const uint32_t l2_10 = (l1_16 ^ l1_2) ^ 1u;
    const uint32_t l2_11 = l1_26 ^ 1u;
    const uint32_t l2_12 = l1_19;
    const uint32_t l2_13 = l1_25 ^ 1u;
    const uint32_t l2_14 = l1_29;
    const uint32_t l2_15 = l1_8 ^ l1_12;
    const uint32_t l2_16 = (l1_4 | l1_7) ^ 1u;
    const uint32_t l2_17 = l1_23 ^ l1_14;
    const uint32_t l2_18 = (l1_27 | l1_22) ^ 1u;
    const uint32_t l2_19 = l1_11;
    const uint32_t l2_20 = l1_4 ^ 1u;
    const uint32_t l2_21 = l1_8 ^ l1_21;
    const uint32_t l2_22 = l1_3 ^ l1_10;
    const uint32_t l2_23 = (l1_18 & l1_15) ^ 1u;
    const uint32_t l2_24 = (l1_19 | l1_21) ^ 1u;
    const uint32_t l2_25 = l1_13 & (l1_10 ^ 1u);
    const uint32_t l2_26 = l1_9 ^ l1_28;
    const uint32_t l2_27 = (l1_0 ^ l1_6) ^ 1u;
    const uint32_t l2_28 = l1_25;
    const uint32_t l2_29 = l1_31 ^ 1u;
    const uint32_t l2_30 = l1_18 ^ 1u;
    const uint32_t l2_31 = (l1_14 ^ l1_28) ^ 1u;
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
