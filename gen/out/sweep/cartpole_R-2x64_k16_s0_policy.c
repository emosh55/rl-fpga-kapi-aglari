/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin. */
#include "cartpole_R-2x64_k16_s0_policy.h"
#include "thermo.h"

const float n11_policy_thresholds[N11_POLICY_D * N11_POLICY_K] = {
    -0.344268948f, -0.330797851f, -0.320521623f, -0.313625723f, -0.307961434f, -0.30305475f, -0.298671514f, -0.293613106f, -0.287993908f, -0.280632198f, -0.269839078f, -0.255017251f, -0.233364686f, -0.201604456f, -0.153594717f, -0.0450571552f,
    -0.230704397f, -0.19902575f, -0.185523033f, -0.167434976f, -0.153423145f, -0.0532517172f, -0.0349940546f, -0.0193136632f, -0.0020761441f, 0.00583031168f, 0.0208049323f, 0.0317386203f, 0.0428656004f, 0.145814538f, 0.175620556f, 0.205123678f,
    -0.0071925479f, -0.00487268344f, -0.00375767634f, -0.00282612839f, -0.00196148758f, -0.00113293622f, -0.000313941069f, 0.000504778058f, 0.00136023806f, 0.00217468967f, 0.00296850642f, 0.00376605964f, 0.00459638564f, 0.00555518689f, 0.00697123818f, 0.0119017437f,
    -0.323138177f, -0.287823379f, -0.237688988f, -0.149700075f, -0.069810845f, -0.0509640649f, -0.0371428244f, -0.0180530734f, -0.00402470771f, 0.0184843335f, 0.0485977568f, 0.10990648f, 0.208468229f, 0.241277948f, 0.266770065f, 0.296273351f,
};

void n11_policy_scores(const uint32_t in[N11_POLICY_W], int s[N11_POLICY_A])
{
    /* giris bitleri: 48/64 kullaniliyor (madde 2: i. bit = in[i/32] >> i%32) */
    const uint32_t x0 = (in[0] >> 0) & 1u;
    const uint32_t x1 = (in[0] >> 1) & 1u;
    const uint32_t x2 = (in[0] >> 2) & 1u;
    const uint32_t x4 = (in[0] >> 4) & 1u;
    const uint32_t x5 = (in[0] >> 5) & 1u;
    const uint32_t x7 = (in[0] >> 7) & 1u;
    const uint32_t x8 = (in[0] >> 8) & 1u;
    const uint32_t x9 = (in[0] >> 9) & 1u;
    const uint32_t x10 = (in[0] >> 10) & 1u;
    const uint32_t x11 = (in[0] >> 11) & 1u;
    const uint32_t x13 = (in[0] >> 13) & 1u;
    const uint32_t x14 = (in[0] >> 14) & 1u;
    const uint32_t x16 = (in[0] >> 16) & 1u;
    const uint32_t x17 = (in[0] >> 17) & 1u;
    const uint32_t x18 = (in[0] >> 18) & 1u;
    const uint32_t x19 = (in[0] >> 19) & 1u;
    const uint32_t x21 = (in[0] >> 21) & 1u;
    const uint32_t x23 = (in[0] >> 23) & 1u;
    const uint32_t x24 = (in[0] >> 24) & 1u;
    const uint32_t x25 = (in[0] >> 25) & 1u;
    const uint32_t x26 = (in[0] >> 26) & 1u;
    const uint32_t x29 = (in[0] >> 29) & 1u;
    const uint32_t x30 = (in[0] >> 30) & 1u;
    const uint32_t x31 = (in[0] >> 31) & 1u;
    const uint32_t x32 = (in[1] >> 0) & 1u;
    const uint32_t x33 = (in[1] >> 1) & 1u;
    const uint32_t x34 = (in[1] >> 2) & 1u;
    const uint32_t x35 = (in[1] >> 3) & 1u;
    const uint32_t x36 = (in[1] >> 4) & 1u;
    const uint32_t x38 = (in[1] >> 6) & 1u;
    const uint32_t x39 = (in[1] >> 7) & 1u;
    const uint32_t x40 = (in[1] >> 8) & 1u;
    const uint32_t x41 = (in[1] >> 9) & 1u;
    const uint32_t x42 = (in[1] >> 10) & 1u;
    const uint32_t x44 = (in[1] >> 12) & 1u;
    const uint32_t x45 = (in[1] >> 13) & 1u;
    const uint32_t x46 = (in[1] >> 14) & 1u;
    const uint32_t x47 = (in[1] >> 15) & 1u;
    const uint32_t x50 = (in[1] >> 18) & 1u;
    const uint32_t x51 = (in[1] >> 19) & 1u;
    const uint32_t x56 = (in[1] >> 24) & 1u;
    const uint32_t x57 = (in[1] >> 25) & 1u;
    const uint32_t x58 = (in[1] >> 26) & 1u;
    const uint32_t x59 = (in[1] >> 27) & 1u;
    const uint32_t x60 = (in[1] >> 28) & 1u;
    const uint32_t x61 = (in[1] >> 29) & 1u;
    const uint32_t x62 = (in[1] >> 30) & 1u;
    const uint32_t x63 = (in[1] >> 31) & 1u;
    /* katman 1: 50/64 kapi kullaniliyor */
    const uint32_t l1_0 = x25 & x61;
    const uint32_t l1_1 = x29 | x0;
    const uint32_t l1_2 = (x36 ^ x59) ^ 1u;
    const uint32_t l1_3 = x19 & (x7 ^ 1u);
    const uint32_t l1_5 = x36;
    const uint32_t l1_6 = x18 ^ x57;
    const uint32_t l1_7 = x17 | x38;
    const uint32_t l1_8 = x47 | x42;
    const uint32_t l1_10 = (x34 | x45) ^ 1u;
    const uint32_t l1_11 = (x41 & x44) ^ 1u;
    const uint32_t l1_12 = (x63 ^ x33) ^ 1u;
    const uint32_t l1_13 = (x46 | x10) ^ 1u;
    const uint32_t l1_14 = (x21 ^ x39) ^ 1u;
    const uint32_t l1_15 = x2 ^ 1u;
    const uint32_t l1_16 = x26 ^ x50;
    const uint32_t l1_17 = x35 & (x14 ^ 1u);
    const uint32_t l1_18 = x18 ^ x5;
    const uint32_t l1_19 = (x50 | x44) ^ 1u;
    const uint32_t l1_20 = 0u;
    const uint32_t l1_21 = x32 ^ 1u;
    const uint32_t l1_22 = x47 ^ x16;
    const uint32_t l1_23 = x23 ^ 1u;
    const uint32_t l1_24 = x59 & x35;
    const uint32_t l1_25 = (x23 & x4) ^ 1u;
    const uint32_t l1_26 = x38 & (x60 ^ 1u);
    const uint32_t l1_29 = x61 ^ x32;
    const uint32_t l1_31 = x26 & x25;
    const uint32_t l1_32 = x62 | x56;
    const uint32_t l1_33 = 1u;
    const uint32_t l1_34 = (x44 ^ 1u) & x61;
    const uint32_t l1_36 = x51 ^ x8;
    const uint32_t l1_38 = x45 ^ 1u;
    const uint32_t l1_39 = x63 ^ x26;
    const uint32_t l1_41 = x45;
    const uint32_t l1_42 = (x11 ^ x26) ^ 1u;
    const uint32_t l1_44 = (x1 ^ 1u) & x39;
    const uint32_t l1_45 = 1u;
    const uint32_t l1_47 = x1;
    const uint32_t l1_48 = 0u;
    const uint32_t l1_49 = x17 | x35;
    const uint32_t l1_50 = x14 | (x13 ^ 1u);
    const uint32_t l1_51 = 1u;
    const uint32_t l1_52 = x30 ^ 1u;
    const uint32_t l1_56 = (x24 & x40) ^ 1u;
    const uint32_t l1_57 = x31 & x51;
    const uint32_t l1_58 = x45;
    const uint32_t l1_59 = (x58 ^ 1u) & x9;
    const uint32_t l1_61 = x29;
    const uint32_t l1_62 = x31 | x61;
    const uint32_t l1_63 = (x47 ^ x14) ^ 1u;
    /* katman 2: 64/64 kapi kullaniliyor */
    const uint32_t l2_0 = 1u;
    const uint32_t l2_1 = (l1_51 ^ 1u) & l1_21;
    const uint32_t l2_2 = (l1_2 | l1_59) ^ 1u;
    const uint32_t l2_3 = 1u;
    const uint32_t l2_4 = l1_48;
    const uint32_t l2_5 = (l1_14 | l1_32) ^ 1u;
    const uint32_t l2_6 = (l1_11 ^ l1_31) ^ 1u;
    const uint32_t l2_7 = (l1_62 ^ 1u) & l1_31;
    const uint32_t l2_8 = (l1_19 ^ 1u) | l1_61;
    const uint32_t l2_9 = (l1_62 & l1_59) ^ 1u;
    const uint32_t l2_10 = 0u;
    const uint32_t l2_11 = l1_49 & l1_50;
    const uint32_t l2_12 = (l1_5 | l1_58) ^ 1u;
    const uint32_t l2_13 = l1_13 ^ 1u;
    const uint32_t l2_14 = l1_24 & (l1_12 ^ 1u);
    const uint32_t l2_15 = (l1_0 ^ 1u) | l1_0;
    const uint32_t l2_16 = 1u;
    const uint32_t l2_17 = 0u;
    const uint32_t l2_18 = l1_5 ^ 1u;
    const uint32_t l2_19 = l1_11 | l1_7;
    const uint32_t l2_20 = (l1_16 & l1_56) ^ 1u;
    const uint32_t l2_21 = l1_59 ^ 1u;
    const uint32_t l2_22 = l1_58 ^ l1_63;
    const uint32_t l2_23 = (l1_15 ^ 1u) & l1_20;
    const uint32_t l2_24 = (l1_14 & l1_52) ^ 1u;
    const uint32_t l2_25 = (l1_8 ^ 1u) & l1_26;
    const uint32_t l2_26 = l1_10 | (l1_7 ^ 1u);
    const uint32_t l2_27 = (l1_41 ^ l1_24) ^ 1u;
    const uint32_t l2_28 = l1_61;
    const uint32_t l2_29 = l1_33 | l1_39;
    const uint32_t l2_30 = l1_26 & (l1_63 ^ 1u);
    const uint32_t l2_31 = 0u;
    const uint32_t l2_32 = l1_12;
    const uint32_t l2_33 = (l1_39 ^ l1_17) ^ 1u;
    const uint32_t l2_34 = l1_14 & (l1_2 ^ 1u);
    const uint32_t l2_35 = l1_61 ^ 1u;
    const uint32_t l2_36 = (l1_2 ^ 1u) & l1_21;
    const uint32_t l2_37 = l1_10 ^ l1_1;
    const uint32_t l2_38 = (l1_0 ^ l1_42) ^ 1u;
    const uint32_t l2_39 = l1_57 ^ 1u;
    const uint32_t l2_40 = l1_34 ^ 1u;
    const uint32_t l2_41 = l1_18;
    const uint32_t l2_42 = (l1_47 ^ l1_26) ^ 1u;
    const uint32_t l2_43 = l1_57;
    const uint32_t l2_44 = l1_36 & l1_59;
    const uint32_t l2_45 = (l1_44 & l1_38) ^ 1u;
    const uint32_t l2_46 = l1_22;
    const uint32_t l2_47 = 1u;
    const uint32_t l2_48 = 1u;
    const uint32_t l2_49 = (l1_29 ^ l1_6) ^ 1u;
    const uint32_t l2_50 = l1_15 ^ l1_49;
    const uint32_t l2_51 = 0u;
    const uint32_t l2_52 = l1_34;
    const uint32_t l2_53 = (l1_45 ^ 1u) & l1_31;
    const uint32_t l2_54 = 0u;
    const uint32_t l2_55 = l1_26 ^ 1u;
    const uint32_t l2_56 = 0u;
    const uint32_t l2_57 = 0u;
    const uint32_t l2_58 = 1u;
    const uint32_t l2_59 = 1u;
    const uint32_t l2_60 = (l1_26 | l1_22) ^ 1u;
    const uint32_t l2_61 = (l1_3 & l1_16) ^ 1u;
    const uint32_t l2_62 = l1_23 ^ 1u;
    const uint32_t l2_63 = l1_44 | l1_25;
    s[0] = (int)(l2_0 + l2_1 + l2_2 + l2_3 + l2_4 + l2_5 + l2_6 + l2_7 + l2_8 + l2_9 + l2_10 + l2_11 + l2_12 + l2_13 + l2_14 + l2_15 + l2_16 + l2_17 + l2_18 + l2_19 + l2_20 + l2_21 + l2_22 + l2_23 + l2_24 + l2_25 + l2_26 + l2_27 + l2_28 + l2_29 + l2_30 + l2_31);
    s[1] = (int)(l2_32 + l2_33 + l2_34 + l2_35 + l2_36 + l2_37 + l2_38 + l2_39 + l2_40 + l2_41 + l2_42 + l2_43 + l2_44 + l2_45 + l2_46 + l2_47 + l2_48 + l2_49 + l2_50 + l2_51 + l2_52 + l2_53 + l2_54 + l2_55 + l2_56 + l2_57 + l2_58 + l2_59 + l2_60 + l2_61 + l2_62 + l2_63);
}

int n11_policy(const uint32_t in[N11_POLICY_W])
{
    int s[N11_POLICY_A];
    n11_policy_scores(in, s);
    int best = 0;  /* madde 5: esitlikte en kucuk indeks */
    for (int k = 1; k < N11_POLICY_A; k++)
        if (s[k] > s[best])
            best = k;
    return best;
}

int n11_policy_from_obs(const float x[N11_POLICY_D])
{
    uint32_t w[N11_POLICY_W];
    thermo_encode(x, N11_POLICY_D, N11_POLICY_K, n11_policy_thresholds, w);
    return n11_policy(w);
}
