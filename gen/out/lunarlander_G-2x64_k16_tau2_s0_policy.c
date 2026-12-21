/* Otomatik uretildi: gen/gen_c.py (commit 4fb5f3d). Elle degistirmeyin. */
#include "lunarlander_G-2x64_k16_tau2_s0_policy.h"
#include "thermo.h"

const float policy_thresholds[POLICY_D * POLICY_K] = {
    -0.276625186f, -0.22508648f, -0.176001698f, -0.136383891f, -0.0998292938f, -0.0721596852f, -0.0464702621f, -0.0162938219f, 0.00913084764f, 0.0356289037f, 0.0626807213f, 0.0873923302f, 0.109070763f, 0.151604116f, 0.181564778f, 0.267007589f,
    -0.0155610517f, -0.00603842363f, -0.00110534672f, -0.000887229457f, 0.0272122771f, 0.118898675f, 0.214973882f, 0.315217376f, 0.420108885f, 0.529935598f, 0.645583153f, 0.767462015f, 0.895972729f, 1.03124273f, 1.17567563f, 1.33425283f,
    -0.280801862f, -0.165104404f, -0.107362173f, -0.0687057301f, -0.0386241227f, -0.0127131138f, -0.00112163776f, 1.84019171e-07f, 0.00371447648f, 0.0139714554f, 0.0364252254f, 0.0688040257f, 0.0996865034f, 0.137048304f, 0.182168663f, 0.250412643f,
    -0.352092385f, -0.327837139f, -0.309665799f, -0.294273943f, -0.279243261f, -0.265512407f, -0.253004551f, -0.241308391f, -0.229924813f, -0.218234032f, -0.202864826f, -0.15242222f, -0.000188647537f, -1.55409338e-10f, 2.22869021e-05f, 0.0175697524f,
    -0.144114688f, -0.105441272f, -0.0664852858f, -0.0463775173f, -0.0303866733f, -0.0196180306f, -0.00961701293f, -0.00204629987f, -8.67156268e-05f, 0.00257836957f, 0.00973125175f, 0.0201896541f, 0.0346043594f, 0.0540071055f, 0.0884414241f, 0.17738007f,
    -0.0987566635f, -0.061190743f, -0.043172054f, -0.0293880701f, -0.0180955343f, -0.00864538085f, -0.00100688566f, -9.54610613e-08f, 1.74252546e-05f, 0.00275826384f, 0.0104142074f, 0.0194001906f, 0.0290784668f, 0.0407832339f, 0.0573673546f, 0.0843571723f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f,
};

void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A])
{
    /* giris bitleri: 96/128 kullaniliyor (madde 2: i. bit = in[i/32] >> i%32) */
    const uint32_t x2 = (in[0] >> 2) & 1u;
    const uint32_t x3 = (in[0] >> 3) & 1u;
    const uint32_t x4 = (in[0] >> 4) & 1u;
    const uint32_t x5 = (in[0] >> 5) & 1u;
    const uint32_t x8 = (in[0] >> 8) & 1u;
    const uint32_t x9 = (in[0] >> 9) & 1u;
    const uint32_t x12 = (in[0] >> 12) & 1u;
    const uint32_t x13 = (in[0] >> 13) & 1u;
    const uint32_t x14 = (in[0] >> 14) & 1u;
    const uint32_t x15 = (in[0] >> 15) & 1u;
    const uint32_t x16 = (in[0] >> 16) & 1u;
    const uint32_t x18 = (in[0] >> 18) & 1u;
    const uint32_t x19 = (in[0] >> 19) & 1u;
    const uint32_t x20 = (in[0] >> 20) & 1u;
    const uint32_t x24 = (in[0] >> 24) & 1u;
    const uint32_t x25 = (in[0] >> 25) & 1u;
    const uint32_t x26 = (in[0] >> 26) & 1u;
    const uint32_t x27 = (in[0] >> 27) & 1u;
    const uint32_t x28 = (in[0] >> 28) & 1u;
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
    const uint32_t x42 = (in[1] >> 10) & 1u;
    const uint32_t x43 = (in[1] >> 11) & 1u;
    const uint32_t x45 = (in[1] >> 13) & 1u;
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
    const uint32_t x62 = (in[1] >> 30) & 1u;
    const uint32_t x63 = (in[1] >> 31) & 1u;
    const uint32_t x64 = (in[2] >> 0) & 1u;
    const uint32_t x65 = (in[2] >> 1) & 1u;
    const uint32_t x66 = (in[2] >> 2) & 1u;
    const uint32_t x67 = (in[2] >> 3) & 1u;
    const uint32_t x68 = (in[2] >> 4) & 1u;
    const uint32_t x69 = (in[2] >> 5) & 1u;
    const uint32_t x71 = (in[2] >> 7) & 1u;
    const uint32_t x72 = (in[2] >> 8) & 1u;
    const uint32_t x73 = (in[2] >> 9) & 1u;
    const uint32_t x74 = (in[2] >> 10) & 1u;
    const uint32_t x75 = (in[2] >> 11) & 1u;
    const uint32_t x76 = (in[2] >> 12) & 1u;
    const uint32_t x77 = (in[2] >> 13) & 1u;
    const uint32_t x78 = (in[2] >> 14) & 1u;
    const uint32_t x79 = (in[2] >> 15) & 1u;
    const uint32_t x80 = (in[2] >> 16) & 1u;
    const uint32_t x81 = (in[2] >> 17) & 1u;
    const uint32_t x82 = (in[2] >> 18) & 1u;
    const uint32_t x83 = (in[2] >> 19) & 1u;
    const uint32_t x84 = (in[2] >> 20) & 1u;
    const uint32_t x85 = (in[2] >> 21) & 1u;
    const uint32_t x86 = (in[2] >> 22) & 1u;
    const uint32_t x90 = (in[2] >> 26) & 1u;
    const uint32_t x92 = (in[2] >> 28) & 1u;
    const uint32_t x95 = (in[2] >> 31) & 1u;
    const uint32_t x96 = (in[3] >> 0) & 1u;
    const uint32_t x97 = (in[3] >> 1) & 1u;
    const uint32_t x98 = (in[3] >> 2) & 1u;
    const uint32_t x99 = (in[3] >> 3) & 1u;
    const uint32_t x100 = (in[3] >> 4) & 1u;
    const uint32_t x101 = (in[3] >> 5) & 1u;
    const uint32_t x105 = (in[3] >> 9) & 1u;
    const uint32_t x107 = (in[3] >> 11) & 1u;
    const uint32_t x108 = (in[3] >> 12) & 1u;
    const uint32_t x109 = (in[3] >> 13) & 1u;
    const uint32_t x110 = (in[3] >> 14) & 1u;
    const uint32_t x111 = (in[3] >> 15) & 1u;
    const uint32_t x112 = (in[3] >> 16) & 1u;
    const uint32_t x114 = (in[3] >> 18) & 1u;
    const uint32_t x115 = (in[3] >> 19) & 1u;
    const uint32_t x116 = (in[3] >> 20) & 1u;
    const uint32_t x117 = (in[3] >> 21) & 1u;
    const uint32_t x118 = (in[3] >> 22) & 1u;
    const uint32_t x120 = (in[3] >> 24) & 1u;
    const uint32_t x121 = (in[3] >> 25) & 1u;
    const uint32_t x123 = (in[3] >> 27) & 1u;
    const uint32_t x126 = (in[3] >> 30) & 1u;
    const uint32_t x127 = (in[3] >> 31) & 1u;
    /* katman 1: 63/64 kapi kullaniliyor */
    const uint32_t l1_0 = x51;
    const uint32_t l1_1 = x63 ^ 1u;
    const uint32_t l1_2 = (x49 ^ 1u) | x92;
    const uint32_t l1_3 = x27 ^ 1u;
    const uint32_t l1_4 = x3 ^ 1u;
    const uint32_t l1_5 = x114 | (x77 ^ 1u);
    const uint32_t l1_6 = x121;
    const uint32_t l1_7 = (x31 | x98) ^ 1u;
    const uint32_t l1_8 = x33 ^ 1u;
    const uint32_t l1_9 = x18 | x73;
    const uint32_t l1_10 = x48 ^ 1u;
    const uint32_t l1_11 = x8;
    const uint32_t l1_12 = (x43 & x2) ^ 1u;
    const uint32_t l1_13 = (x120 | x97) ^ 1u;
    const uint32_t l1_14 = (x4 | x82) ^ 1u;
    const uint32_t l1_15 = (x118 | x66) ^ 1u;
    const uint32_t l1_16 = x96 ^ 1u;
    const uint32_t l1_17 = x110 | (x36 ^ 1u);
    const uint32_t l1_18 = x95 ^ 1u;
    const uint32_t l1_19 = (x105 & x57) ^ 1u;
    const uint32_t l1_20 = x108;
    const uint32_t l1_21 = x24 & x12;
    const uint32_t l1_22 = (x29 & x19) ^ 1u;
    const uint32_t l1_23 = (x56 | x80) ^ 1u;
    const uint32_t l1_24 = x90 & x115;
    const uint32_t l1_25 = x58;
    const uint32_t l1_27 = x79;
    const uint32_t l1_28 = x126 ^ 1u;
    const uint32_t l1_29 = x64 & (x47 ^ 1u);
    const uint32_t l1_30 = x59;
    const uint32_t l1_31 = x76 ^ 1u;
    const uint32_t l1_32 = (x84 ^ 1u) | x45;
    const uint32_t l1_33 = (x83 ^ 1u) | x52;
    const uint32_t l1_34 = x5 | x28;
    const uint32_t l1_35 = x101 ^ 1u;
    const uint32_t l1_36 = x50 ^ 1u;
    const uint32_t l1_37 = (x42 & x39) ^ 1u;
    const uint32_t l1_38 = x55 ^ x127;
    const uint32_t l1_39 = (x9 | x107) ^ 1u;
    const uint32_t l1_40 = (x117 ^ 1u) & x15;
    const uint32_t l1_41 = x85 ^ 1u;
    const uint32_t l1_42 = x37;
    const uint32_t l1_43 = x99 ^ 1u;
    const uint32_t l1_44 = x109 | x25;
    const uint32_t l1_45 = x68;
    const uint32_t l1_46 = x32;
    const uint32_t l1_47 = x111 ^ 1u;
    const uint32_t l1_48 = x123 | x72;
    const uint32_t l1_49 = x65 ^ 1u;
    const uint32_t l1_50 = x74;
    const uint32_t l1_51 = (x38 ^ 1u) | x112;
    const uint32_t l1_52 = (x67 ^ x78) ^ 1u;
    const uint32_t l1_53 = (x16 & x54) ^ 1u;
    const uint32_t l1_54 = x35;
    const uint32_t l1_55 = x71 & (x53 ^ 1u);
    const uint32_t l1_56 = x14 | (x69 ^ 1u);
    const uint32_t l1_57 = x116 & x86;
    const uint32_t l1_58 = (x81 ^ 1u) | x13;
    const uint32_t l1_59 = x60;
    const uint32_t l1_60 = x34 ^ 1u;
    const uint32_t l1_61 = x75;
    const uint32_t l1_62 = (x26 ^ x100) ^ 1u;
    const uint32_t l1_63 = x62 & x20;
    /* katman 2: 64/64 kapi kullaniliyor */
    const uint32_t l2_0 = l1_14 ^ l1_4;
    const uint32_t l2_1 = l1_7 ^ 1u;
    const uint32_t l2_2 = l1_56 | (l1_17 ^ 1u);
    const uint32_t l2_3 = (l1_49 ^ 1u) & l1_46;
    const uint32_t l2_4 = l1_53 ^ 1u;
    const uint32_t l2_5 = l1_37 & (l1_27 ^ 1u);
    const uint32_t l2_6 = l1_57 | (l1_15 ^ 1u);
    const uint32_t l2_7 = (l1_52 ^ 1u) | l1_15;
    const uint32_t l2_8 = (l1_19 & l1_1) ^ 1u;
    const uint32_t l2_9 = l1_35 ^ l1_37;
    const uint32_t l2_10 = l1_18;
    const uint32_t l2_11 = l1_0;
    const uint32_t l2_12 = l1_47 | l1_29;
    const uint32_t l2_13 = l1_59 | (l1_5 ^ 1u);
    const uint32_t l2_14 = l1_3 ^ 1u;
    const uint32_t l2_15 = l1_34;
    const uint32_t l2_16 = (l1_27 | l1_12) ^ 1u;
    const uint32_t l2_17 = l1_56;
    const uint32_t l2_18 = l1_17 ^ 1u;
    const uint32_t l2_19 = l1_11 | (l1_47 ^ 1u);
    const uint32_t l2_20 = (l1_55 & l1_21) ^ 1u;
    const uint32_t l2_21 = (l1_43 | l1_50) ^ 1u;
    const uint32_t l2_22 = l1_32;
    const uint32_t l2_23 = (l1_20 ^ 1u) | l1_13;
    const uint32_t l2_24 = 1u;
    const uint32_t l2_25 = l1_54 & (l1_8 ^ 1u);
    const uint32_t l2_26 = l1_42;
    const uint32_t l2_27 = l1_8 ^ l1_13;
    const uint32_t l2_28 = l1_58;
    const uint32_t l2_29 = l1_22 & l1_34;
    const uint32_t l2_30 = l1_29 ^ 1u;
    const uint32_t l2_31 = l1_1 & (l1_50 ^ 1u);
    const uint32_t l2_32 = l1_22 & (l1_59 ^ 1u);
    const uint32_t l2_33 = l1_30 ^ 1u;
    const uint32_t l2_34 = (l1_38 ^ 1u) | l1_24;
    const uint32_t l2_35 = l1_9 & l1_11;
    const uint32_t l2_36 = l1_36;
    const uint32_t l2_37 = l1_41 ^ 1u;
    const uint32_t l2_38 = l1_6 ^ 1u;
    const uint32_t l2_39 = (l1_52 | l1_25) ^ 1u;
    const uint32_t l2_40 = l1_62;
    const uint32_t l2_41 = (l1_44 & l1_33) ^ 1u;
    const uint32_t l2_42 = l1_43 & (l1_31 ^ 1u);
    const uint32_t l2_43 = l1_10 & (l1_40 ^ 1u);
    const uint32_t l2_44 = l1_16 & l1_46;
    const uint32_t l2_45 = l1_10;
    const uint32_t l2_46 = l1_30 ^ 1u;
    const uint32_t l2_47 = (l1_63 ^ 1u) & l1_54;
    const uint32_t l2_48 = 1u;
    const uint32_t l2_49 = l1_18 ^ 1u;
    const uint32_t l2_50 = l1_61 | l1_62;
    const uint32_t l2_51 = l1_57;
    const uint32_t l2_52 = l1_49 ^ 1u;
    const uint32_t l2_53 = (l1_23 ^ 1u) | l1_2;
    const uint32_t l2_54 = l1_28 & l1_12;
    const uint32_t l2_55 = l1_4 | (l1_20 ^ 1u);
    const uint32_t l2_56 = l1_63 ^ l1_9;
    const uint32_t l2_57 = l1_39 & l1_0;
    const uint32_t l2_58 = l1_51 & l1_48;
    const uint32_t l2_59 = l1_61;
    const uint32_t l2_60 = l1_33 ^ l1_53;
    const uint32_t l2_61 = l1_60;
    const uint32_t l2_62 = l1_45;
    const uint32_t l2_63 = l1_14 | (l1_31 ^ 1u);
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
