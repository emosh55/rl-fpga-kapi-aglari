/* Otomatik uretildi: gen/gen_c.py (commit 54d707e). Elle degistirmeyin. */
#include "swingup_G-2x64_k16_tau8_s0_policy.h"
#include "thermo.h"

const float policy_thresholds[POLICY_D * POLICY_K] = {
    -2.04973364f, -1.86767185f, -1.54904187f, -1.53761113f, -1.53561401f, -1.53432238f, -1.53329444f, -1.53242028f, -1.53162277f, -1.5308491f, -1.53002846f, -1.52913153f, -1.52809727f, -1.52679968f, -1.52452087f, -1.43372083f,
    -1.78671253f, -0.347339183f, -0.201579541f, -0.174711928f, -0.15392752f, -0.0509126633f, -0.02830947f, -0.00663744193f, 0.00497402111f, 0.0221729837f, 0.0370576382f, 0.0513597168f, 0.164683521f, 0.196990937f, 0.230986103f, 0.730750442f,
    -0.718021572f, -0.13576524f, 0.982356489f, 0.995604396f, 0.999956787f, 0.999981701f, 0.999986649f, 0.999989808f, 0.999992132f, 0.99999398f, 0.999995589f, 0.999996901f, 0.999997973f, 0.999998868f, 0.999999523f, 0.999999881f,
    -0.19810532f, -0.108377427f, -0.00753140403f, -0.00518025504f, -0.00397846894f, -0.00297332928f, -0.00203701342f, -0.00107245822f, -0.000108544933f, 0.00093320664f, 0.00195136503f, 0.00295636011f, 0.00394652551f, 0.00514275488f, 0.0118876928f, 0.700766802f,
    -0.711785018f, -0.325244039f, -0.280872077f, -0.231628269f, -0.0706277937f, -0.0492748395f, -0.026365608f, -0.00368765043f, 0.0173042975f, 0.0487833917f, 0.0834162906f, 0.236603692f, 0.273328394f, 0.313168973f, 0.561526716f, 3.91090083f,
};

void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A])
{
    /* giris bitleri: 71/80 kullaniliyor (madde 2: i. bit = in[i/32] >> i%32) */
    const uint32_t x0 = (in[0] >> 0) & 1u;
    const uint32_t x1 = (in[0] >> 1) & 1u;
    const uint32_t x2 = (in[0] >> 2) & 1u;
    const uint32_t x3 = (in[0] >> 3) & 1u;
    const uint32_t x4 = (in[0] >> 4) & 1u;
    const uint32_t x5 = (in[0] >> 5) & 1u;
    const uint32_t x6 = (in[0] >> 6) & 1u;
    const uint32_t x7 = (in[0] >> 7) & 1u;
    const uint32_t x8 = (in[0] >> 8) & 1u;
    const uint32_t x10 = (in[0] >> 10) & 1u;
    const uint32_t x11 = (in[0] >> 11) & 1u;
    const uint32_t x12 = (in[0] >> 12) & 1u;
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
    const uint32_t x40 = (in[1] >> 8) & 1u;
    const uint32_t x41 = (in[1] >> 9) & 1u;
    const uint32_t x42 = (in[1] >> 10) & 1u;
    const uint32_t x43 = (in[1] >> 11) & 1u;
    const uint32_t x44 = (in[1] >> 12) & 1u;
    const uint32_t x45 = (in[1] >> 13) & 1u;
    const uint32_t x48 = (in[1] >> 16) & 1u;
    const uint32_t x49 = (in[1] >> 17) & 1u;
    const uint32_t x50 = (in[1] >> 18) & 1u;
    const uint32_t x51 = (in[1] >> 19) & 1u;
    const uint32_t x53 = (in[1] >> 21) & 1u;
    const uint32_t x54 = (in[1] >> 22) & 1u;
    const uint32_t x56 = (in[1] >> 24) & 1u;
    const uint32_t x58 = (in[1] >> 26) & 1u;
    const uint32_t x59 = (in[1] >> 27) & 1u;
    const uint32_t x60 = (in[1] >> 28) & 1u;
    const uint32_t x61 = (in[1] >> 29) & 1u;
    const uint32_t x62 = (in[1] >> 30) & 1u;
    const uint32_t x63 = (in[1] >> 31) & 1u;
    const uint32_t x64 = (in[2] >> 0) & 1u;
    const uint32_t x65 = (in[2] >> 1) & 1u;
    const uint32_t x66 = (in[2] >> 2) & 1u;
    const uint32_t x67 = (in[2] >> 3) & 1u;
    const uint32_t x68 = (in[2] >> 4) & 1u;
    const uint32_t x69 = (in[2] >> 5) & 1u;
    const uint32_t x70 = (in[2] >> 6) & 1u;
    const uint32_t x71 = (in[2] >> 7) & 1u;
    const uint32_t x73 = (in[2] >> 9) & 1u;
    const uint32_t x74 = (in[2] >> 10) & 1u;
    const uint32_t x75 = (in[2] >> 11) & 1u;
    const uint32_t x76 = (in[2] >> 12) & 1u;
    const uint32_t x77 = (in[2] >> 13) & 1u;
    const uint32_t x78 = (in[2] >> 14) & 1u;
    const uint32_t x79 = (in[2] >> 15) & 1u;
    /* katman 1: 64/64 kapi kullaniliyor */
    const uint32_t l1_0 = (x6 | x0) ^ 1u;
    const uint32_t l1_1 = x75 ^ 1u;
    const uint32_t l1_2 = x7 ^ 1u;
    const uint32_t l1_3 = (x1 ^ 1u) & x64;
    const uint32_t l1_4 = (x56 | x41) ^ 1u;
    const uint32_t l1_5 = x53;
    const uint32_t l1_6 = x68;
    const uint32_t l1_7 = (x66 & x64) ^ 1u;
    const uint32_t l1_8 = x56;
    const uint32_t l1_9 = x26;
    const uint32_t l1_10 = x28;
    const uint32_t l1_11 = x29;
    const uint32_t l1_12 = x5;
    const uint32_t l1_13 = x74;
    const uint32_t l1_14 = x30 | x51;
    const uint32_t l1_15 = x50 ^ 1u;
    const uint32_t l1_16 = x63;
    const uint32_t l1_17 = (x31 | x62) ^ 1u;
    const uint32_t l1_18 = (x26 & x0) ^ 1u;
    const uint32_t l1_19 = (x37 | x39) ^ 1u;
    const uint32_t l1_20 = 0u;
    const uint32_t l1_21 = x35 ^ 1u;
    const uint32_t l1_22 = (x32 ^ x77) ^ 1u;
    const uint32_t l1_23 = (x54 ^ x12) ^ 1u;
    const uint32_t l1_24 = x22;
    const uint32_t l1_25 = x17 & (x69 ^ 1u);
    const uint32_t l1_26 = (x29 & x38) ^ 1u;
    const uint32_t l1_27 = (x69 ^ x65) ^ 1u;
    const uint32_t l1_28 = x48;
    const uint32_t l1_29 = x27 ^ x36;
    const uint32_t l1_30 = x71 | (x5 ^ 1u);
    const uint32_t l1_31 = (x59 & x67) ^ 1u;
    const uint32_t l1_32 = (x25 ^ 1u) | x58;
    const uint32_t l1_33 = x8 ^ 1u;
    const uint32_t l1_34 = x32 | (x3 ^ 1u);
    const uint32_t l1_35 = (x21 & x16) ^ 1u;
    const uint32_t l1_36 = x45;
    const uint32_t l1_37 = x24 ^ 1u;
    const uint32_t l1_38 = x14 | x20;
    const uint32_t l1_39 = 0u;
    const uint32_t l1_40 = x30 & (x10 ^ 1u);
    const uint32_t l1_41 = x76 | (x16 ^ 1u);
    const uint32_t l1_42 = x15;
    const uint32_t l1_43 = x31 ^ x49;
    const uint32_t l1_44 = (x60 ^ x23) ^ 1u;
    const uint32_t l1_45 = x74 ^ 1u;
    const uint32_t l1_46 = x77 ^ 1u;
    const uint32_t l1_47 = x33 ^ x4;
    const uint32_t l1_48 = (x11 ^ 1u) & x78;
    const uint32_t l1_49 = x48 & (x37 ^ 1u);
    const uint32_t l1_50 = (x42 ^ x49) ^ 1u;
    const uint32_t l1_51 = x7 | x40;
    const uint32_t l1_52 = (x19 ^ 1u) | x75;
    const uint32_t l1_53 = x70 & x61;
    const uint32_t l1_54 = (x19 | x43) ^ 1u;
    const uint32_t l1_55 = x68 ^ 1u;
    const uint32_t l1_56 = x12 ^ x44;
    const uint32_t l1_57 = x50 & x73;
    const uint32_t l1_58 = (x18 | x40) ^ 1u;
    const uint32_t l1_59 = x71 ^ x2;
    const uint32_t l1_60 = x79 ^ 1u;
    const uint32_t l1_61 = x73;
    const uint32_t l1_62 = x67 ^ 1u;
    const uint32_t l1_63 = (x8 ^ 1u) & x1;
    /* katman 2: 64/64 kapi kullaniliyor */
    const uint32_t l2_0 = l1_33 ^ 1u;
    const uint32_t l2_1 = l1_59;
    const uint32_t l2_2 = l1_51 & (l1_6 ^ 1u);
    const uint32_t l2_3 = l1_42;
    const uint32_t l2_4 = l1_13 ^ l1_32;
    const uint32_t l2_5 = l1_0 ^ 1u;
    const uint32_t l2_6 = l1_49 ^ l1_2;
    const uint32_t l2_7 = l1_48 ^ l1_42;
    const uint32_t l2_8 = l1_34 ^ 1u;
    const uint32_t l2_9 = l1_41 ^ 1u;
    const uint32_t l2_10 = (l1_36 ^ 1u) & l1_17;
    const uint32_t l2_11 = l1_10 ^ l1_40;
    const uint32_t l2_12 = l1_56 | (l1_52 ^ 1u);
    const uint32_t l2_13 = l1_0 ^ 1u;
    const uint32_t l2_14 = l1_29 ^ 1u;
    const uint32_t l2_15 = l1_15 | l1_24;
    const uint32_t l2_16 = (l1_39 | l1_54) ^ 1u;
    const uint32_t l2_17 = (l1_50 ^ l1_9) ^ 1u;
    const uint32_t l2_18 = l1_22;
    const uint32_t l2_19 = (l1_57 ^ l1_58) ^ 1u;
    const uint32_t l2_20 = l1_43 & l1_22;
    const uint32_t l2_21 = l1_23 ^ l1_36;
    const uint32_t l2_22 = (l1_14 & l1_26) ^ 1u;
    const uint32_t l2_23 = (l1_58 ^ 1u) & l1_62;
    const uint32_t l2_24 = (l1_17 ^ l1_1) ^ 1u;
    const uint32_t l2_25 = l1_38;
    const uint32_t l2_26 = l1_7 ^ l1_48;
    const uint32_t l2_27 = (l1_27 ^ l1_4) ^ 1u;
    const uint32_t l2_28 = (l1_16 ^ 1u) & l1_51;
    const uint32_t l2_29 = (l1_18 ^ l1_15) ^ 1u;
    const uint32_t l2_30 = l1_41 ^ 1u;
    const uint32_t l2_31 = (l1_35 ^ l1_53) ^ 1u;
    const uint32_t l2_32 = l1_28;
    const uint32_t l2_33 = l1_7 ^ 1u;
    const uint32_t l2_34 = l1_13 & l1_28;
    const uint32_t l2_35 = l1_12 ^ l1_49;
    const uint32_t l2_36 = (l1_43 & l1_11) ^ 1u;
    const uint32_t l2_37 = l1_29;
    const uint32_t l2_38 = (l1_9 & l1_1) ^ 1u;
    const uint32_t l2_39 = l1_39;
    const uint32_t l2_40 = l1_44 & l1_26;
    const uint32_t l2_41 = l1_38 ^ 1u;
    const uint32_t l2_42 = l1_61 & (l1_19 ^ 1u);
    const uint32_t l2_43 = l1_30 & (l1_25 ^ 1u);
    const uint32_t l2_44 = l1_57 | l1_3;
    const uint32_t l2_45 = (l1_31 ^ l1_35) ^ 1u;
    const uint32_t l2_46 = l1_37 ^ l1_23;
    const uint32_t l2_47 = l1_62 ^ 1u;
    const uint32_t l2_48 = (l1_55 ^ 1u) & l1_60;
    const uint32_t l2_49 = l1_47 ^ l1_32;
    const uint32_t l2_50 = l1_16;
    const uint32_t l2_51 = (l1_59 | l1_45) ^ 1u;
    const uint32_t l2_52 = (l1_21 ^ l1_63) ^ 1u;
    const uint32_t l2_53 = (l1_10 ^ 1u) & l1_8;
    const uint32_t l2_54 = l1_54 | l1_52;
    const uint32_t l2_55 = l1_46 ^ 1u;
    const uint32_t l2_56 = (l1_21 ^ l1_63) ^ 1u;
    const uint32_t l2_57 = l1_18;
    const uint32_t l2_58 = (l1_12 ^ l1_8) ^ 1u;
    const uint32_t l2_59 = l1_20 | (l1_31 ^ 1u);
    const uint32_t l2_60 = l1_25 ^ 1u;
    const uint32_t l2_61 = l1_45 ^ 1u;
    const uint32_t l2_62 = l1_34;
    const uint32_t l2_63 = l1_5 & l1_6;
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
