/* Otomatik uretildi: gen/gen_c.py (commit d0012b0). Elle degistirmeyin. */
#include "cartpole_G-2x64_k16_tau1_s1_policy.h"
#include "thermo.h"

const float policy_thresholds[POLICY_D * POLICY_K] = {
    -0.344268948f, -0.330797851f, -0.320521623f, -0.313625723f, -0.307961434f, -0.30305475f, -0.298671514f, -0.293613106f, -0.287993908f, -0.280632198f, -0.269839078f, -0.255017251f, -0.233364686f, -0.201604456f, -0.153594717f, -0.0450571552f,
    -0.230704397f, -0.19902575f, -0.185523033f, -0.167434976f, -0.153423145f, -0.0532517172f, -0.0349940546f, -0.0193136632f, -0.0020761441f, 0.00583031168f, 0.0208049323f, 0.0317386203f, 0.0428656004f, 0.145814538f, 0.175620556f, 0.205123678f,
    -0.0071925479f, -0.00487268344f, -0.00375767634f, -0.00282612839f, -0.00196148758f, -0.00113293622f, -0.000313941069f, 0.000504778058f, 0.00136023806f, 0.00217468967f, 0.00296850642f, 0.00376605964f, 0.00459638564f, 0.00555518689f, 0.00697123818f, 0.0119017437f,
    -0.323138177f, -0.287823379f, -0.237688988f, -0.149700075f, -0.069810845f, -0.0509640649f, -0.0371428244f, -0.0180530734f, -0.00402470771f, 0.0184843335f, 0.0485977568f, 0.10990648f, 0.208468229f, 0.241277948f, 0.266770065f, 0.296273351f,
};

void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A])
{
    /* giris bitleri: 59/64 kullaniliyor (madde 2: i. bit = in[i/32] >> i%32) */
    const uint32_t x0 = (in[0] >> 0) & 1u;
    const uint32_t x1 = (in[0] >> 1) & 1u;
    const uint32_t x2 = (in[0] >> 2) & 1u;
    const uint32_t x4 = (in[0] >> 4) & 1u;
    const uint32_t x5 = (in[0] >> 5) & 1u;
    const uint32_t x6 = (in[0] >> 6) & 1u;
    const uint32_t x7 = (in[0] >> 7) & 1u;
    const uint32_t x8 = (in[0] >> 8) & 1u;
    const uint32_t x9 = (in[0] >> 9) & 1u;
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
    const uint32_t x32 = (in[1] >> 0) & 1u;
    const uint32_t x33 = (in[1] >> 1) & 1u;
    const uint32_t x35 = (in[1] >> 3) & 1u;
    const uint32_t x36 = (in[1] >> 4) & 1u;
    const uint32_t x37 = (in[1] >> 5) & 1u;
    const uint32_t x38 = (in[1] >> 6) & 1u;
    const uint32_t x39 = (in[1] >> 7) & 1u;
    const uint32_t x42 = (in[1] >> 10) & 1u;
    const uint32_t x43 = (in[1] >> 11) & 1u;
    const uint32_t x44 = (in[1] >> 12) & 1u;
    const uint32_t x45 = (in[1] >> 13) & 1u;
    const uint32_t x46 = (in[1] >> 14) & 1u;
    const uint32_t x47 = (in[1] >> 15) & 1u;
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
    const uint32_t l1_0 = x43 & x44;
    const uint32_t l1_1 = x49 ^ 1u;
    const uint32_t l1_2 = x48 ^ 1u;
    const uint32_t l1_3 = x32;
    const uint32_t l1_4 = x60 ^ 1u;
    const uint32_t l1_5 = (x39 & x54) ^ 1u;
    const uint32_t l1_6 = (x53 ^ 1u) & x42;
    const uint32_t l1_7 = x55 ^ 1u;
    const uint32_t l1_8 = (x37 & x15) ^ 1u;
    const uint32_t l1_9 = x4;
    const uint32_t l1_10 = x56;
    const uint32_t l1_11 = x46 & (x46 ^ 1u);
    const uint32_t l1_12 = x37;
    const uint32_t l1_13 = x16;
    const uint32_t l1_14 = x6 ^ 1u;
    const uint32_t l1_15 = x35 & (x5 ^ 1u);
    const uint32_t l1_16 = x63;
    const uint32_t l1_17 = x57 | x23;
    const uint32_t l1_18 = (x45 ^ x28) ^ 1u;
    const uint32_t l1_20 = x6;
    const uint32_t l1_21 = x24 ^ 1u;
    const uint32_t l1_22 = (x62 | x61) ^ 1u;
    const uint32_t l1_23 = x20 ^ 1u;
    const uint32_t l1_24 = x12 ^ 1u;
    const uint32_t l1_25 = (x9 ^ 1u) & x18;
    const uint32_t l1_26 = x52;
    const uint32_t l1_27 = x63;
    const uint32_t l1_28 = x13 ^ x29;
    const uint32_t l1_29 = (x29 | x51) ^ 1u;
    const uint32_t l1_30 = x20;
    const uint32_t l1_31 = (x25 ^ x22) ^ 1u;
    const uint32_t l1_32 = x16 ^ 1u;
    const uint32_t l1_33 = x2;
    const uint32_t l1_34 = x44 & x38;
    const uint32_t l1_35 = x52 ^ 1u;
    const uint32_t l1_36 = x11 & (x38 ^ 1u);
    const uint32_t l1_37 = 1u;
    const uint32_t l1_38 = x61;
    const uint32_t l1_39 = x7 ^ x23;
    const uint32_t l1_40 = x31 & x8;
    const uint32_t l1_41 = x50;
    const uint32_t l1_42 = x49;
    const uint32_t l1_43 = x31 | x17;
    const uint32_t l1_44 = x24 | x33;
    const uint32_t l1_45 = (x0 ^ 1u) | x26;
    const uint32_t l1_46 = x25;
    const uint32_t l1_47 = x60 & (x12 ^ 1u);
    const uint32_t l1_48 = x53;
    const uint32_t l1_49 = x62 | x58;
    const uint32_t l1_50 = 1u;
    const uint32_t l1_51 = x2 | x0;
    const uint32_t l1_52 = x18 & x21;
    const uint32_t l1_53 = (x19 | x36) ^ 1u;
    const uint32_t l1_54 = (x30 | x14) ^ 1u;
    const uint32_t l1_55 = (x33 ^ 1u) | x48;
    const uint32_t l1_56 = (x59 & x51) ^ 1u;
    const uint32_t l1_57 = x27;
    const uint32_t l1_58 = (x47 ^ 1u) | x14;
    const uint32_t l1_59 = x47;
    const uint32_t l1_60 = x9 ^ x19;
    const uint32_t l1_61 = (x17 | x1) ^ 1u;
    const uint32_t l1_62 = x30;
    const uint32_t l1_63 = x21 | (x4 ^ 1u);
    /* katman 2: 64/64 kapi kullaniliyor */
    const uint32_t l2_0 = l1_10 ^ 1u;
    const uint32_t l2_1 = (l1_43 & l1_9) ^ 1u;
    const uint32_t l2_2 = l1_34 | (l1_62 ^ 1u);
    const uint32_t l2_3 = (l1_8 ^ l1_5) ^ 1u;
    const uint32_t l2_4 = l1_15 | l1_60;
    const uint32_t l2_5 = l1_59 ^ 1u;
    const uint32_t l2_6 = l1_61;
    const uint32_t l2_7 = (l1_41 ^ 1u) & l1_12;
    const uint32_t l2_8 = (l1_42 & l1_26) ^ 1u;
    const uint32_t l2_9 = l1_7 | (l1_13 ^ 1u);
    const uint32_t l2_10 = l1_31 & l1_4;
    const uint32_t l2_11 = l1_52 ^ 1u;
    const uint32_t l2_12 = l1_1 | (l1_28 ^ 1u);
    const uint32_t l2_13 = l1_46 ^ 1u;
    const uint32_t l2_14 = (l1_40 ^ 1u) | l1_54;
    const uint32_t l2_15 = l1_56;
    const uint32_t l2_16 = (l1_16 ^ 1u) | l1_36;
    const uint32_t l2_17 = (l1_53 & l1_63) ^ 1u;
    const uint32_t l2_18 = (l1_38 ^ l1_34) ^ 1u;
    const uint32_t l2_19 = l1_3 ^ 1u;
    const uint32_t l2_20 = l1_30 ^ 1u;
    const uint32_t l2_21 = l1_58 ^ l1_55;
    const uint32_t l2_22 = (l1_60 ^ l1_23) ^ 1u;
    const uint32_t l2_23 = l1_56;
    const uint32_t l2_24 = (l1_30 ^ 1u) | l1_54;
    const uint32_t l2_25 = l1_51 ^ 1u;
    const uint32_t l2_26 = l1_50 ^ l1_42;
    const uint32_t l2_27 = l1_24 ^ l1_57;
    const uint32_t l2_28 = l1_55 | l1_5;
    const uint32_t l2_29 = (l1_49 & l1_3) ^ 1u;
    const uint32_t l2_30 = l1_48 ^ 1u;
    const uint32_t l2_31 = l1_41 ^ 1u;
    const uint32_t l2_32 = l1_0 | (l1_1 ^ 1u);
    const uint32_t l2_33 = (l1_25 ^ 1u) & l1_52;
    const uint32_t l2_34 = l1_11 | (l1_61 ^ 1u);
    const uint32_t l2_35 = (l1_21 & l1_35) ^ 1u;
    const uint32_t l2_36 = l1_17;
    const uint32_t l2_37 = l1_14 ^ 1u;
    const uint32_t l2_38 = (l1_32 ^ l1_22) ^ 1u;
    const uint32_t l2_39 = l1_32 ^ 1u;
    const uint32_t l2_40 = l1_29 ^ 1u;
    const uint32_t l2_41 = l1_44 | (l1_24 ^ 1u);
    const uint32_t l2_42 = l1_10 | l1_39;
    const uint32_t l2_43 = l1_59 & l1_18;
    const uint32_t l2_44 = l1_16 ^ l1_45;
    const uint32_t l2_45 = l1_4 ^ 1u;
    const uint32_t l2_46 = l1_36 ^ 1u;
    const uint32_t l2_47 = l1_58 ^ 1u;
    const uint32_t l2_48 = l1_37 & (l1_2 ^ 1u);
    const uint32_t l2_49 = l1_27 ^ l1_33;
    const uint32_t l2_50 = l1_49 & l1_13;
    const uint32_t l2_51 = l1_57 & l1_40;
    const uint32_t l2_52 = (l1_28 ^ 1u) & l1_51;
    const uint32_t l2_53 = l1_29 ^ 1u;
    const uint32_t l2_54 = l1_31;
    const uint32_t l2_55 = (l1_6 ^ l1_18) ^ 1u;
    const uint32_t l2_56 = l1_2 ^ 1u;
    const uint32_t l2_57 = l1_46 & l1_62;
    const uint32_t l2_58 = l1_27;
    const uint32_t l2_59 = l1_63 ^ l1_47;
    const uint32_t l2_60 = l1_22 ^ 1u;
    const uint32_t l2_61 = (l1_23 ^ l1_9) ^ 1u;
    const uint32_t l2_62 = (l1_35 ^ 1u) | l1_20;
    const uint32_t l2_63 = l1_25;
    s[0] = (int)(l2_0 + l2_1 + l2_2 + l2_3 + l2_4 + l2_5 + l2_6 + l2_7 + l2_8 + l2_9 + l2_10 + l2_11 + l2_12 + l2_13 + l2_14 + l2_15 + l2_16 + l2_17 + l2_18 + l2_19 + l2_20 + l2_21 + l2_22 + l2_23 + l2_24 + l2_25 + l2_26 + l2_27 + l2_28 + l2_29 + l2_30 + l2_31);
    s[1] = (int)(l2_32 + l2_33 + l2_34 + l2_35 + l2_36 + l2_37 + l2_38 + l2_39 + l2_40 + l2_41 + l2_42 + l2_43 + l2_44 + l2_45 + l2_46 + l2_47 + l2_48 + l2_49 + l2_50 + l2_51 + l2_52 + l2_53 + l2_54 + l2_55 + l2_56 + l2_57 + l2_58 + l2_59 + l2_60 + l2_61 + l2_62 + l2_63);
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
