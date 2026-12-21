/* Otomatik uretildi: gen/gen_c.py (commit d0012b0). Elle degistirmeyin. */
#include "acrobot_G-2x48_k16_tau2_s0_policy.h"
#include "thermo.h"

const float policy_thresholds[POLICY_D * POLICY_K] = {
    -0.191058517f, -0.0377445519f, 0.131302521f, 0.256051123f, 0.43091011f, 0.528936803f, 0.654812694f, 0.743127882f, 0.818184912f, 0.856509268f, 0.923117936f, 0.957357228f, 0.975671589f, 0.987287104f, 0.995575368f, 0.998879254f,
    -0.987687171f, -0.942618966f, -0.819603741f, -0.641415f, -0.49605906f, -0.278622359f, -0.154902145f, -0.0442283116f, 0.0489448421f, 0.157751292f, 0.285026789f, 0.503878295f, 0.642191529f, 0.828138351f, 0.949596345f, 0.986723125f,
    -0.97587949f, -0.895962656f, -0.748857677f, -0.522988617f, -0.270121038f, -0.061910931f, 0.190129906f, 0.345697105f, 0.484012872f, 0.587691665f, 0.699833572f, 0.829972267f, 0.877912104f, 0.919656873f, 0.971755028f, 0.99479121f,
    -0.972031593f, -0.91974777f, -0.822687924f, -0.703544199f, -0.535739124f, -0.417062759f, -0.235215411f, -0.0779082403f, 0.0682391375f, 0.216022164f, 0.395834506f, 0.522316635f, 0.682409167f, 0.812948883f, 0.917667449f, 0.972417474f,
    -3.64405012f, -2.95740032f, -2.1935122f, -1.69316721f, -1.15994489f, -0.70395565f, -0.381356627f, -0.13539277f, 0.159112066f, 0.403770685f, 0.72564137f, 1.18570364f, 1.73940718f, 2.23177075f, 3.02211952f, 3.67665839f,
    -5.28182697f, -4.02493238f, -2.96785021f, -2.34054923f, -1.68688428f, -1.05710995f, -0.663423181f, -0.15532741f, 0.353750616f, 0.783072889f, 1.28243291f, 1.91047037f, 2.55601883f, 3.13998556f, 4.24454927f, 5.66239452f,
};

void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A])
{
    /* giris bitleri: 66/96 kullaniliyor (madde 2: i. bit = in[i/32] >> i%32) */
    const uint32_t x0 = (in[0] >> 0) & 1u;
    const uint32_t x1 = (in[0] >> 1) & 1u;
    const uint32_t x2 = (in[0] >> 2) & 1u;
    const uint32_t x7 = (in[0] >> 7) & 1u;
    const uint32_t x9 = (in[0] >> 9) & 1u;
    const uint32_t x11 = (in[0] >> 11) & 1u;
    const uint32_t x16 = (in[0] >> 16) & 1u;
    const uint32_t x17 = (in[0] >> 17) & 1u;
    const uint32_t x18 = (in[0] >> 18) & 1u;
    const uint32_t x21 = (in[0] >> 21) & 1u;
    const uint32_t x22 = (in[0] >> 22) & 1u;
    const uint32_t x24 = (in[0] >> 24) & 1u;
    const uint32_t x25 = (in[0] >> 25) & 1u;
    const uint32_t x27 = (in[0] >> 27) & 1u;
    const uint32_t x28 = (in[0] >> 28) & 1u;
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
    const uint32_t x41 = (in[1] >> 9) & 1u;
    const uint32_t x42 = (in[1] >> 10) & 1u;
    const uint32_t x44 = (in[1] >> 12) & 1u;
    const uint32_t x46 = (in[1] >> 14) & 1u;
    const uint32_t x47 = (in[1] >> 15) & 1u;
    const uint32_t x48 = (in[1] >> 16) & 1u;
    const uint32_t x49 = (in[1] >> 17) & 1u;
    const uint32_t x50 = (in[1] >> 18) & 1u;
    const uint32_t x51 = (in[1] >> 19) & 1u;
    const uint32_t x53 = (in[1] >> 21) & 1u;
    const uint32_t x55 = (in[1] >> 23) & 1u;
    const uint32_t x57 = (in[1] >> 25) & 1u;
    const uint32_t x60 = (in[1] >> 28) & 1u;
    const uint32_t x61 = (in[1] >> 29) & 1u;
    const uint32_t x62 = (in[1] >> 30) & 1u;
    const uint32_t x63 = (in[1] >> 31) & 1u;
    const uint32_t x64 = (in[2] >> 0) & 1u;
    const uint32_t x66 = (in[2] >> 2) & 1u;
    const uint32_t x68 = (in[2] >> 4) & 1u;
    const uint32_t x69 = (in[2] >> 5) & 1u;
    const uint32_t x70 = (in[2] >> 6) & 1u;
    const uint32_t x71 = (in[2] >> 7) & 1u;
    const uint32_t x72 = (in[2] >> 8) & 1u;
    const uint32_t x73 = (in[2] >> 9) & 1u;
    const uint32_t x74 = (in[2] >> 10) & 1u;
    const uint32_t x75 = (in[2] >> 11) & 1u;
    const uint32_t x78 = (in[2] >> 14) & 1u;
    const uint32_t x80 = (in[2] >> 16) & 1u;
    const uint32_t x82 = (in[2] >> 18) & 1u;
    const uint32_t x83 = (in[2] >> 19) & 1u;
    const uint32_t x84 = (in[2] >> 20) & 1u;
    const uint32_t x85 = (in[2] >> 21) & 1u;
    const uint32_t x86 = (in[2] >> 22) & 1u;
    const uint32_t x87 = (in[2] >> 23) & 1u;
    const uint32_t x88 = (in[2] >> 24) & 1u;
    const uint32_t x89 = (in[2] >> 25) & 1u;
    const uint32_t x90 = (in[2] >> 26) & 1u;
    const uint32_t x91 = (in[2] >> 27) & 1u;
    const uint32_t x92 = (in[2] >> 28) & 1u;
    const uint32_t x93 = (in[2] >> 29) & 1u;
    const uint32_t x95 = (in[2] >> 31) & 1u;
    /* katman 1: 45/48 kapi kullaniliyor */
    const uint32_t l1_0 = x11 | x1;
    const uint32_t l1_1 = (x36 | x24) ^ 1u;
    const uint32_t l1_2 = x53 ^ 1u;
    const uint32_t l1_3 = x35 | (x38 ^ 1u);
    const uint32_t l1_4 = (x18 ^ 1u) & x68;
    const uint32_t l1_5 = (x55 & x61) ^ 1u;
    const uint32_t l1_6 = 1u;
    const uint32_t l1_7 = x49 ^ x64;
    const uint32_t l1_8 = x84;
    const uint32_t l1_10 = x83;
    const uint32_t l1_11 = (x78 ^ 1u) | x50;
    const uint32_t l1_12 = x46 ^ 1u;
    const uint32_t l1_13 = x17 & (x34 ^ 1u);
    const uint32_t l1_15 = x25 & (x70 ^ 1u);
    const uint32_t l1_16 = 0u;
    const uint32_t l1_17 = x42 & (x87 ^ 1u);
    const uint32_t l1_18 = x85 ^ 1u;
    const uint32_t l1_19 = x95 | x88;
    const uint32_t l1_20 = 0u;
    const uint32_t l1_21 = x51 & x28;
    const uint32_t l1_22 = x27 | (x74 ^ 1u);
    const uint32_t l1_23 = (x44 & x47) ^ 1u;
    const uint32_t l1_24 = x21 ^ 1u;
    const uint32_t l1_25 = (x32 ^ 1u) & x82;
    const uint32_t l1_26 = x30 ^ 1u;
    const uint32_t l1_27 = x93;
    const uint32_t l1_28 = x72;
    const uint32_t l1_29 = (x22 | x89) ^ 1u;
    const uint32_t l1_30 = x86 ^ 1u;
    const uint32_t l1_31 = 1u;
    const uint32_t l1_32 = x92;
    const uint32_t l1_33 = x57 & (x39 ^ 1u);
    const uint32_t l1_35 = (x33 | x9) ^ 1u;
    const uint32_t l1_36 = (x73 ^ 1u) | x91;
    const uint32_t l1_37 = x16 & (x69 ^ 1u);
    const uint32_t l1_38 = x60 ^ x80;
    const uint32_t l1_39 = x0 | x41;
    const uint32_t l1_40 = x37 ^ 1u;
    const uint32_t l1_41 = x48 ^ x31;
    const uint32_t l1_42 = x71;
    const uint32_t l1_43 = x90;
    const uint32_t l1_44 = (x2 & x62) ^ 1u;
    const uint32_t l1_45 = x66;
    const uint32_t l1_46 = x63 & (x7 ^ 1u);
    const uint32_t l1_47 = x75 ^ 1u;
    /* katman 2: 48/48 kapi kullaniliyor */
    const uint32_t l2_0 = l1_24;
    const uint32_t l2_1 = l1_41 ^ l1_27;
    const uint32_t l2_2 = l1_21 ^ 1u;
    const uint32_t l2_3 = l1_30;
    const uint32_t l2_4 = (l1_46 ^ l1_47) ^ 1u;
    const uint32_t l2_5 = (l1_2 & l1_3) ^ 1u;
    const uint32_t l2_6 = (l1_25 ^ l1_19) ^ 1u;
    const uint32_t l2_7 = l1_19 ^ 1u;
    const uint32_t l2_8 = l1_7 ^ 1u;
    const uint32_t l2_9 = (l1_36 ^ 1u) | l1_4;
    const uint32_t l2_10 = l1_32 ^ 1u;
    const uint32_t l2_11 = l1_42 & (l1_15 ^ 1u);
    const uint32_t l2_12 = (l1_7 | l1_32) ^ 1u;
    const uint32_t l2_13 = l1_27 ^ 1u;
    const uint32_t l2_14 = l1_41;
    const uint32_t l2_15 = l1_18 & (l1_40 ^ 1u);
    const uint32_t l2_16 = (l1_4 | l1_12) ^ 1u;
    const uint32_t l2_17 = l1_45 ^ 1u;
    const uint32_t l2_18 = l1_39 ^ 1u;
    const uint32_t l2_19 = l1_16;
    const uint32_t l2_20 = (l1_42 ^ 1u) & l1_29;
    const uint32_t l2_21 = (l1_31 | l1_6) ^ 1u;
    const uint32_t l2_22 = l1_3 ^ 1u;
    const uint32_t l2_23 = l1_18 & l1_40;
    const uint32_t l2_24 = l1_16;
    const uint32_t l2_25 = l1_11 ^ 1u;
    const uint32_t l2_26 = l1_13;
    const uint32_t l2_27 = (l1_31 | l1_38) ^ 1u;
    const uint32_t l2_28 = (l1_28 ^ 1u) & l1_5;
    const uint32_t l2_29 = l1_21 & l1_36;
    const uint32_t l2_30 = l1_25;
    const uint32_t l2_31 = l1_23 ^ 1u;
    const uint32_t l2_32 = l1_22 & l1_10;
    const uint32_t l2_33 = l1_24 ^ 1u;
    const uint32_t l2_34 = l1_47 ^ l1_33;
    const uint32_t l2_35 = l1_37;
    const uint32_t l2_36 = l1_44 & (l1_1 ^ 1u);
    const uint32_t l2_37 = l1_0 ^ l1_28;
    const uint32_t l2_38 = l1_30 ^ 1u;
    const uint32_t l2_39 = (l1_29 | l1_46) ^ 1u;
    const uint32_t l2_40 = l1_17 ^ 1u;
    const uint32_t l2_41 = (l1_26 ^ 1u) | l1_13;
    const uint32_t l2_42 = l1_43;
    const uint32_t l2_43 = l1_17 ^ l1_11;
    const uint32_t l2_44 = l1_43;
    const uint32_t l2_45 = (l1_39 & l1_1) ^ 1u;
    const uint32_t l2_46 = l1_35 | (l1_33 ^ 1u);
    const uint32_t l2_47 = (l1_20 ^ 1u) & l1_8;
    s[0] = (int)(l2_0 + l2_1 + l2_2 + l2_3 + l2_4 + l2_5 + l2_6 + l2_7 + l2_8 + l2_9 + l2_10 + l2_11 + l2_12 + l2_13 + l2_14 + l2_15);
    s[1] = (int)(l2_16 + l2_17 + l2_18 + l2_19 + l2_20 + l2_21 + l2_22 + l2_23 + l2_24 + l2_25 + l2_26 + l2_27 + l2_28 + l2_29 + l2_30 + l2_31);
    s[2] = (int)(l2_32 + l2_33 + l2_34 + l2_35 + l2_36 + l2_37 + l2_38 + l2_39 + l2_40 + l2_41 + l2_42 + l2_43 + l2_44 + l2_45 + l2_46 + l2_47);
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
