/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin. */
#include "cartpole_R-2x32_k16_s0_policy.h"
#include "thermo.h"

const float n10_policy_thresholds[N10_POLICY_D * N10_POLICY_K] = {
    -0.344268948f, -0.330797851f, -0.320521623f, -0.313625723f, -0.307961434f, -0.30305475f, -0.298671514f, -0.293613106f, -0.287993908f, -0.280632198f, -0.269839078f, -0.255017251f, -0.233364686f, -0.201604456f, -0.153594717f, -0.0450571552f,
    -0.230704397f, -0.19902575f, -0.185523033f, -0.167434976f, -0.153423145f, -0.0532517172f, -0.0349940546f, -0.0193136632f, -0.0020761441f, 0.00583031168f, 0.0208049323f, 0.0317386203f, 0.0428656004f, 0.145814538f, 0.175620556f, 0.205123678f,
    -0.0071925479f, -0.00487268344f, -0.00375767634f, -0.00282612839f, -0.00196148758f, -0.00113293622f, -0.000313941069f, 0.000504778058f, 0.00136023806f, 0.00217468967f, 0.00296850642f, 0.00376605964f, 0.00459638564f, 0.00555518689f, 0.00697123818f, 0.0119017437f,
    -0.323138177f, -0.287823379f, -0.237688988f, -0.149700075f, -0.069810845f, -0.0509640649f, -0.0371428244f, -0.0180530734f, -0.00402470771f, 0.0184843335f, 0.0485977568f, 0.10990648f, 0.208468229f, 0.241277948f, 0.266770065f, 0.296273351f,
};

void n10_policy_scores(const uint32_t in[N10_POLICY_W], int s[N10_POLICY_A])
{
    /* giris bitleri: 32/64 kullaniliyor (madde 2: i. bit = in[i/32] >> i%32) */
    const uint32_t x0 = (in[0] >> 0) & 1u;
    const uint32_t x1 = (in[0] >> 1) & 1u;
    const uint32_t x5 = (in[0] >> 5) & 1u;
    const uint32_t x6 = (in[0] >> 6) & 1u;
    const uint32_t x8 = (in[0] >> 8) & 1u;
    const uint32_t x9 = (in[0] >> 9) & 1u;
    const uint32_t x10 = (in[0] >> 10) & 1u;
    const uint32_t x11 = (in[0] >> 11) & 1u;
    const uint32_t x12 = (in[0] >> 12) & 1u;
    const uint32_t x13 = (in[0] >> 13) & 1u;
    const uint32_t x15 = (in[0] >> 15) & 1u;
    const uint32_t x16 = (in[0] >> 16) & 1u;
    const uint32_t x17 = (in[0] >> 17) & 1u;
    const uint32_t x18 = (in[0] >> 18) & 1u;
    const uint32_t x23 = (in[0] >> 23) & 1u;
    const uint32_t x24 = (in[0] >> 24) & 1u;
    const uint32_t x26 = (in[0] >> 26) & 1u;
    const uint32_t x28 = (in[0] >> 28) & 1u;
    const uint32_t x35 = (in[1] >> 3) & 1u;
    const uint32_t x38 = (in[1] >> 6) & 1u;
    const uint32_t x40 = (in[1] >> 8) & 1u;
    const uint32_t x42 = (in[1] >> 10) & 1u;
    const uint32_t x45 = (in[1] >> 13) & 1u;
    const uint32_t x47 = (in[1] >> 15) & 1u;
    const uint32_t x48 = (in[1] >> 16) & 1u;
    const uint32_t x51 = (in[1] >> 19) & 1u;
    const uint32_t x54 = (in[1] >> 22) & 1u;
    const uint32_t x58 = (in[1] >> 26) & 1u;
    const uint32_t x59 = (in[1] >> 27) & 1u;
    const uint32_t x60 = (in[1] >> 28) & 1u;
    const uint32_t x62 = (in[1] >> 30) & 1u;
    const uint32_t x63 = (in[1] >> 31) & 1u;
    /* katman 1: 25/32 kapi kullaniliyor */
    const uint32_t l1_0 = 0u;
    const uint32_t l1_1 = x0 ^ x10;
    const uint32_t l1_2 = (x45 ^ 1u) | x42;
    const uint32_t l1_3 = x62 | x47;
    const uint32_t l1_4 = (x38 & x0) ^ 1u;
    const uint32_t l1_5 = x63 | x23;
    const uint32_t l1_6 = x15 & x6;
    const uint32_t l1_10 = x1 & x12;
    const uint32_t l1_11 = (x10 ^ x38) ^ 1u;
    const uint32_t l1_12 = (x51 | x26) ^ 1u;
    const uint32_t l1_13 = (x1 ^ 1u) | x40;
    const uint32_t l1_14 = x35 | x16;
    const uint32_t l1_15 = (x59 ^ x8) ^ 1u;
    const uint32_t l1_16 = (x35 ^ 1u) | x5;
    const uint32_t l1_17 = x24 & (x26 ^ 1u);
    const uint32_t l1_18 = (x11 | x48) ^ 1u;
    const uint32_t l1_19 = (x40 | x60) ^ 1u;
    const uint32_t l1_21 = x17 | (x28 ^ 1u);
    const uint32_t l1_23 = x54 & x13;
    const uint32_t l1_24 = x60 & (x18 ^ 1u);
    const uint32_t l1_25 = (x9 ^ 1u) & x16;
    const uint32_t l1_26 = x58 ^ 1u;
    const uint32_t l1_27 = x23;
    const uint32_t l1_28 = (x47 | x16) ^ 1u;
    const uint32_t l1_29 = (x5 & x42) ^ 1u;
    /* katman 2: 32/32 kapi kullaniliyor */
    const uint32_t l2_0 = l1_29 ^ 1u;
    const uint32_t l2_1 = (l1_19 | l1_29) ^ 1u;
    const uint32_t l2_2 = (l1_12 | l1_11) ^ 1u;
    const uint32_t l2_3 = l1_24 ^ 1u;
    const uint32_t l2_4 = (l1_26 ^ 1u) & l1_16;
    const uint32_t l2_5 = l1_23 | l1_23;
    const uint32_t l2_6 = l1_1 ^ 1u;
    const uint32_t l2_7 = (l1_18 ^ 1u) & l1_27;
    const uint32_t l2_8 = (l1_5 & l1_21) ^ 1u;
    const uint32_t l2_9 = (l1_29 ^ l1_2) ^ 1u;
    const uint32_t l2_10 = (l1_13 ^ 1u) & l1_28;
    const uint32_t l2_11 = l1_27;
    const uint32_t l2_12 = (l1_13 ^ 1u) | l1_0;
    const uint32_t l2_13 = (l1_19 ^ 1u) & l1_19;
    const uint32_t l2_14 = l1_13 ^ 1u;
    const uint32_t l2_15 = l1_10 ^ 1u;
    const uint32_t l2_16 = (l1_17 | l1_6) ^ 1u;
    const uint32_t l2_17 = l1_11;
    const uint32_t l2_18 = l1_19 | (l1_16 ^ 1u);
    const uint32_t l2_19 = l1_3 ^ l1_18;
    const uint32_t l2_20 = l1_16 | (l1_23 ^ 1u);
    const uint32_t l2_21 = l1_13 | (l1_13 ^ 1u);
    const uint32_t l2_22 = l1_13 & (l1_15 ^ 1u);
    const uint32_t l2_23 = 1u;
    const uint32_t l2_24 = (l1_18 ^ l1_2) ^ 1u;
    const uint32_t l2_25 = (l1_25 ^ 1u) & l1_4;
    const uint32_t l2_26 = (l1_18 ^ 1u) & l1_18;
    const uint32_t l2_27 = l1_1 ^ 1u;
    const uint32_t l2_28 = l1_14 | (l1_5 ^ 1u);
    const uint32_t l2_29 = l1_18;
    const uint32_t l2_30 = l1_17 | l1_0;
    const uint32_t l2_31 = l1_10 & l1_24;
    s[0] = (int)(l2_0 + l2_1 + l2_2 + l2_3 + l2_4 + l2_5 + l2_6 + l2_7 + l2_8 + l2_9 + l2_10 + l2_11 + l2_12 + l2_13 + l2_14 + l2_15);
    s[1] = (int)(l2_16 + l2_17 + l2_18 + l2_19 + l2_20 + l2_21 + l2_22 + l2_23 + l2_24 + l2_25 + l2_26 + l2_27 + l2_28 + l2_29 + l2_30 + l2_31);
}

int n10_policy(const uint32_t in[N10_POLICY_W])
{
    int s[N10_POLICY_A];
    n10_policy_scores(in, s);
    int best = 0;  /* madde 5: esitlikte en kucuk indeks */
    for (int k = 1; k < N10_POLICY_A; k++)
        if (s[k] > s[best])
            best = k;
    return best;
}

int n10_policy_from_obs(const float x[N10_POLICY_D])
{
    uint32_t w[N10_POLICY_W];
    thermo_encode(x, N10_POLICY_D, N10_POLICY_K, n10_policy_thresholds, w);
    return n10_policy(w);
}
