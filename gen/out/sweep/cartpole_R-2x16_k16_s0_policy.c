/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin. */
#include "cartpole_R-2x16_k16_s0_policy.h"
#include "thermo.h"

const float n9_policy_thresholds[N9_POLICY_D * N9_POLICY_K] = {
    -0.344268948f, -0.330797851f, -0.320521623f, -0.313625723f, -0.307961434f, -0.30305475f, -0.298671514f, -0.293613106f, -0.287993908f, -0.280632198f, -0.269839078f, -0.255017251f, -0.233364686f, -0.201604456f, -0.153594717f, -0.0450571552f,
    -0.230704397f, -0.19902575f, -0.185523033f, -0.167434976f, -0.153423145f, -0.0532517172f, -0.0349940546f, -0.0193136632f, -0.0020761441f, 0.00583031168f, 0.0208049323f, 0.0317386203f, 0.0428656004f, 0.145814538f, 0.175620556f, 0.205123678f,
    -0.0071925479f, -0.00487268344f, -0.00375767634f, -0.00282612839f, -0.00196148758f, -0.00113293622f, -0.000313941069f, 0.000504778058f, 0.00136023806f, 0.00217468967f, 0.00296850642f, 0.00376605964f, 0.00459638564f, 0.00555518689f, 0.00697123818f, 0.0119017437f,
    -0.323138177f, -0.287823379f, -0.237688988f, -0.149700075f, -0.069810845f, -0.0509640649f, -0.0371428244f, -0.0180530734f, -0.00402470771f, 0.0184843335f, 0.0485977568f, 0.10990648f, 0.208468229f, 0.241277948f, 0.266770065f, 0.296273351f,
};

void n9_policy_scores(const uint32_t in[N9_POLICY_W], int s[N9_POLICY_A])
{
    /* giris bitleri: 22/64 kullaniliyor (madde 2: i. bit = in[i/32] >> i%32) */
    const uint32_t x4 = (in[0] >> 4) & 1u;
    const uint32_t x6 = (in[0] >> 6) & 1u;
    const uint32_t x7 = (in[0] >> 7) & 1u;
    const uint32_t x8 = (in[0] >> 8) & 1u;
    const uint32_t x14 = (in[0] >> 14) & 1u;
    const uint32_t x16 = (in[0] >> 16) & 1u;
    const uint32_t x17 = (in[0] >> 17) & 1u;
    const uint32_t x29 = (in[0] >> 29) & 1u;
    const uint32_t x33 = (in[1] >> 1) & 1u;
    const uint32_t x34 = (in[1] >> 2) & 1u;
    const uint32_t x35 = (in[1] >> 3) & 1u;
    const uint32_t x44 = (in[1] >> 12) & 1u;
    const uint32_t x45 = (in[1] >> 13) & 1u;
    const uint32_t x46 = (in[1] >> 14) & 1u;
    const uint32_t x49 = (in[1] >> 17) & 1u;
    const uint32_t x50 = (in[1] >> 18) & 1u;
    const uint32_t x51 = (in[1] >> 19) & 1u;
    const uint32_t x52 = (in[1] >> 20) & 1u;
    const uint32_t x54 = (in[1] >> 22) & 1u;
    const uint32_t x56 = (in[1] >> 24) & 1u;
    const uint32_t x58 = (in[1] >> 26) & 1u;
    const uint32_t x60 = (in[1] >> 28) & 1u;
    /* katman 1: 14/16 kapi kullaniliyor */
    const uint32_t l1_0 = (x34 ^ 1u) | x8;
    const uint32_t l1_2 = x44;
    const uint32_t l1_3 = x46 & (x7 ^ 1u);
    const uint32_t l1_4 = (x6 ^ x45) ^ 1u;
    const uint32_t l1_5 = (x50 | x35) ^ 1u;
    const uint32_t l1_6 = (x17 ^ 1u) & x46;
    const uint32_t l1_7 = x16 ^ x52;
    const uint32_t l1_8 = x14 | x4;
    const uint32_t l1_9 = x51 ^ 1u;
    const uint32_t l1_10 = x56 | (x58 ^ 1u);
    const uint32_t l1_12 = x50 | (x33 ^ 1u);
    const uint32_t l1_13 = (x49 ^ 1u) & x54;
    const uint32_t l1_14 = x58 & x60;
    const uint32_t l1_15 = x29 & x44;
    /* katman 2: 16/16 kapi kullaniliyor */
    const uint32_t l2_0 = (l1_2 ^ 1u) | l1_4;
    const uint32_t l2_1 = l1_7 ^ 1u;
    const uint32_t l2_2 = (l1_7 & l1_10) ^ 1u;
    const uint32_t l2_3 = 0u;
    const uint32_t l2_4 = (l1_5 | l1_15) ^ 1u;
    const uint32_t l2_5 = l1_9 ^ 1u;
    const uint32_t l2_6 = l1_12 | (l1_6 ^ 1u);
    const uint32_t l2_7 = (l1_14 ^ l1_2) ^ 1u;
    const uint32_t l2_8 = 0u;
    const uint32_t l2_9 = l1_4 & l1_8;
    const uint32_t l2_10 = l1_13 | l1_2;
    const uint32_t l2_11 = l1_0 & l1_12;
    const uint32_t l2_12 = (l1_0 ^ l1_3) ^ 1u;
    const uint32_t l2_13 = (l1_14 ^ 1u) | l1_6;
    const uint32_t l2_14 = l1_13 ^ 1u;
    const uint32_t l2_15 = (l1_5 | l1_0) ^ 1u;
    s[0] = (int)(l2_0 + l2_1 + l2_2 + l2_3 + l2_4 + l2_5 + l2_6 + l2_7);
    s[1] = (int)(l2_8 + l2_9 + l2_10 + l2_11 + l2_12 + l2_13 + l2_14 + l2_15);
}

int n9_policy(const uint32_t in[N9_POLICY_W])
{
    int s[N9_POLICY_A];
    n9_policy_scores(in, s);
    int best = 0;  /* madde 5: esitlikte en kucuk indeks */
    for (int k = 1; k < N9_POLICY_A; k++)
        if (s[k] > s[best])
            best = k;
    return best;
}

int n9_policy_from_obs(const float x[N9_POLICY_D])
{
    uint32_t w[N9_POLICY_W];
    thermo_encode(x, N9_POLICY_D, N9_POLICY_K, n9_policy_thresholds, w);
    return n9_policy(w);
}
