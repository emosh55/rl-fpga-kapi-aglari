/* Otomatik uretildi: gen/gen_klasik_c.py. CartPole-v1 K-lin_b0_s0 (bit 0). */
#include <stdint.h>
#include "k2_klasik.h"
static const float k2_mu[4] = {-0.25857454538345337f, -0.032049424946308136f, -2.8401798772392794e-05f, 0.00032376759918406606f};
static const float k2_sd[4] = {0.09188234806060791f, 0.14990118145942688f, 0.011740743182599545f, 0.20238719880580902f};
static const float k2_W0[2][4] = {{-1.0627769231796265f, -1.743196964263916f, -0.2895963490009308f, -3.3252429962158203f}, {0.17180252075195312f, 2.2346765995025635f, 0.6001424789428711f, 3.6828582286834717f}};
static const float k2_B0[2] = {-0.00042852782644331455f, 0.037543587386608124f};
int k2_policy_from_obs(const float *x)
{
    float h0[4];
    for (int i = 0; i < 4; i++) h0[i] = (x[i] - k2_mu[i]) / k2_sd[i];
    float h1[2];
    for (int o = 0; o < 2; o++) {
        float s = 0.0f;
        for (int k = 0; k < 4; k++) s += k2_W0[o][k] * h0[k];
        s += k2_B0[o];
        h1[o] = s;
    }
    int best = 0;
    for (int a = 1; a < 2; a++) if (h1[a] > h1[best]) best = a;   /* esitlikte en kucuk */
    return best;
}
