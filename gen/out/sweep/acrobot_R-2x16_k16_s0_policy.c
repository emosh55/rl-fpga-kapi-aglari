/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin. */
#include "acrobot_R-2x16_k16_s0_policy.h"
#include "thermo.h"

const float n16_policy_thresholds[N16_POLICY_D * N16_POLICY_K] = {
    -0.191058517f, -0.0377445519f, 0.131302521f, 0.256051123f, 0.43091011f, 0.528936803f, 0.654812694f, 0.743127882f, 0.818184912f, 0.856509268f, 0.923117936f, 0.957357228f, 0.975671589f, 0.987287104f, 0.995575368f, 0.998879254f,
    -0.987687171f, -0.942618966f, -0.819603741f, -0.641415f, -0.49605906f, -0.278622359f, -0.154902145f, -0.0442283116f, 0.0489448421f, 0.157751292f, 0.285026789f, 0.503878295f, 0.642191529f, 0.828138351f, 0.949596345f, 0.986723125f,
    -0.97587949f, -0.895962656f, -0.748857677f, -0.522988617f, -0.270121038f, -0.061910931f, 0.190129906f, 0.345697105f, 0.484012872f, 0.587691665f, 0.699833572f, 0.829972267f, 0.877912104f, 0.919656873f, 0.971755028f, 0.99479121f,
    -0.972031593f, -0.91974777f, -0.822687924f, -0.703544199f, -0.535739124f, -0.417062759f, -0.235215411f, -0.0779082403f, 0.0682391375f, 0.216022164f, 0.395834506f, 0.522316635f, 0.682409167f, 0.812948883f, 0.917667449f, 0.972417474f,
    -3.64405012f, -2.95740032f, -2.1935122f, -1.69316721f, -1.15994489f, -0.70395565f, -0.381356627f, -0.13539277f, 0.159112066f, 0.403770685f, 0.72564137f, 1.18570364f, 1.73940718f, 2.23177075f, 3.02211952f, 3.67665839f,
    -5.28182697f, -4.02493238f, -2.96785021f, -2.34054923f, -1.68688428f, -1.05710995f, -0.663423181f, -0.15532741f, 0.353750616f, 0.783072889f, 1.28243291f, 1.91047037f, 2.55601883f, 3.13998556f, 4.24454927f, 5.66239452f,
};

void n16_policy_scores(const uint32_t in[N16_POLICY_W], int s[N16_POLICY_A])
{
    /* giris bitleri: 21/96 kullaniliyor (madde 2: i. bit = in[i/32] >> i%32) */
    const uint32_t x6 = (in[0] >> 6) & 1u;
    const uint32_t x9 = (in[0] >> 9) & 1u;
    const uint32_t x13 = (in[0] >> 13) & 1u;
    const uint32_t x16 = (in[0] >> 16) & 1u;
    const uint32_t x21 = (in[0] >> 21) & 1u;
    const uint32_t x25 = (in[0] >> 25) & 1u;
    const uint32_t x44 = (in[1] >> 12) & 1u;
    const uint32_t x50 = (in[1] >> 18) & 1u;
    const uint32_t x52 = (in[1] >> 20) & 1u;
    const uint32_t x53 = (in[1] >> 21) & 1u;
    const uint32_t x66 = (in[2] >> 2) & 1u;
    const uint32_t x67 = (in[2] >> 3) & 1u;
    const uint32_t x70 = (in[2] >> 6) & 1u;
    const uint32_t x73 = (in[2] >> 9) & 1u;
    const uint32_t x75 = (in[2] >> 11) & 1u;
    const uint32_t x76 = (in[2] >> 12) & 1u;
    const uint32_t x78 = (in[2] >> 14) & 1u;
    const uint32_t x81 = (in[2] >> 17) & 1u;
    const uint32_t x85 = (in[2] >> 21) & 1u;
    const uint32_t x87 = (in[2] >> 23) & 1u;
    const uint32_t x91 = (in[2] >> 27) & 1u;
    /* katman 1: 13/16 kapi kullaniliyor */
    const uint32_t l1_0 = (x52 ^ 1u) | x13;
    const uint32_t l1_1 = (x16 ^ x6) ^ 1u;
    const uint32_t l1_2 = x66;
    const uint32_t l1_4 = (x9 ^ x67) ^ 1u;
    const uint32_t l1_5 = (x75 | x53) ^ 1u;
    const uint32_t l1_6 = (x25 ^ 1u) & x70;
    const uint32_t l1_7 = x25 ^ x78;
    const uint32_t l1_8 = x21 | x6;
    const uint32_t l1_10 = x85 | (x87 ^ 1u);
    const uint32_t l1_12 = x76 | (x50 ^ 1u);
    const uint32_t l1_13 = (x73 ^ 1u) & x81;
    const uint32_t l1_14 = x87 & x91;
    const uint32_t l1_15 = x44 & x66;
    /* katman 2: 18/18 kapi kullaniliyor */
    const uint32_t l2_0 = (l1_7 ^ 1u) | l1_15;
    const uint32_t l2_1 = l1_1 ^ 1u;
    const uint32_t l2_2 = (l1_5 & l1_6) ^ 1u;
    const uint32_t l2_3 = 0u;
    const uint32_t l2_4 = (l1_12 | l1_5) ^ 1u;
    const uint32_t l2_5 = l1_14 ^ 1u;
    const uint32_t l2_6 = l1_15 | (l1_2 ^ 1u);
    const uint32_t l2_7 = (l1_4 ^ l1_12) ^ 1u;
    const uint32_t l2_8 = 0u;
    const uint32_t l2_9 = l1_0 & l1_6;
    const uint32_t l2_10 = l1_0 | l1_13;
    const uint32_t l2_11 = l1_14 & l1_0;
    const uint32_t l2_12 = (l1_15 ^ l1_1) ^ 1u;
    const uint32_t l2_13 = (l1_5 ^ 1u) | l1_4;
    const uint32_t l2_14 = l1_2 ^ 1u;
    const uint32_t l2_15 = (l1_8 | l1_15) ^ 1u;
    const uint32_t l2_16 = l1_10 & (l1_13 ^ 1u);
    const uint32_t l2_17 = l1_10 | l1_10;
    s[0] = (int)(l2_0 + l2_1 + l2_2 + l2_3 + l2_4 + l2_5);
    s[1] = (int)(l2_6 + l2_7 + l2_8 + l2_9 + l2_10 + l2_11);
    s[2] = (int)(l2_12 + l2_13 + l2_14 + l2_15 + l2_16 + l2_17);
}

int n16_policy(const uint32_t in[N16_POLICY_W])
{
    int s[N16_POLICY_A];
    n16_policy_scores(in, s);
    int best = 0;  /* madde 5: esitlikte en kucuk indeks */
    for (int k = 1; k < N16_POLICY_A; k++)
        if (s[k] > s[best])
            best = k;
    return best;
}

int n16_policy_from_obs(const float x[N16_POLICY_D])
{
    uint32_t w[N16_POLICY_W];
    thermo_encode(x, N16_POLICY_D, N16_POLICY_K, n16_policy_thresholds, w);
    return n16_policy(w);
}
