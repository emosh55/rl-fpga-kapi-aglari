/* Otomatik uretildi: gen/gen_klasik_c.py. CartPole-v1 K-lin_b8_s0 (bit 8). */
#include <stdint.h>
#include "k1_klasik.h"
static const float k1_mu[4] = {-0.25857454538345337f, -0.032049424946308136f, -2.8401798772392794e-05f, 0.00032376759918406606f};
static const float k1_sd[4] = {0.09188234806060791f, 0.14990118145942688f, 0.011740743182599545f, 0.20238719880580902f};
static const int8_t k1_W0[2][4] = {{-33, -55, -10, -106}, {5, 71, 20, 117}};
static const int32_t k1_B0[2] = {3, 35};   /* sapma << 0 */
int k1_policy_from_obs(const float *x)
{
    int32_t h0[4];
    for (int i = 0; i < 4; i++) {
        float t = (x[i] - k1_mu[i]) / k1_sd[i] * 32.0f + 0.5f;
        if (t < -128.0f) t = -128.0f; else if (t > 127.0f) t = 127.0f;   /* tamsayi sinirla: floor(sat(t)) = sat(floor(t)) */
        int32_t q = (int32_t)t; if ((float)q > t) q--;   /* floor, libm'siz */
        h0[i] = q;
    }
    int32_t h1[2];
    for (int o = 0; o < 2; o++) {
        int32_t s = 0;
        for (int k = 0; k < 4; k++) s += k1_W0[o][k] * h0[k];
        s += k1_B0[o];
        h1[o] = s;
    }
    int best = 0;
    for (int a = 1; a < 2; a++) if (h1[a] > h1[best]) best = a;   /* esitlikte en kucuk */
    return best;
}
