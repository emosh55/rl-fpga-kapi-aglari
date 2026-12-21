/* Otomatik uretildi: gen/gen_klasik_c.py. CartPole-v1 K-16_b8_s0 (bit 8). */
#include <stdint.h>
#include "k3_klasik.h"
static const float k3_mu[4] = {-0.25857454538345337f, -0.032049424946308136f, -2.8401798772392794e-05f, 0.00032376759918406606f};
static const float k3_sd[4] = {0.09188234806060791f, 0.14990118145942688f, 0.011740743182599545f, 0.20238719880580902f};
static const int8_t k3_W0[16][4] = {{17, -8, 23, 55}, {-15, 52, -56, -24}, {9, 34, 3, 47}, {9, -17, -3, 47}, {-1, -27, 24, -13}, {-34, -30, 0, -65}, {35, 106, 16, 119}, {-1, -28, -10, -57}, {-22, -15, -1, 45}, {-21, 27, -13, -71}, {-41, 2, 26, 46}, {17, -61, -21, -72}, {21, -12, -4, -63}, {16, 44, -9, 66}, {7, -25, -31, 13}, {5, -32, 7, 65}};
static const int32_t k3_B0[16] = {-388, 374, 892, -210, 1482, 2038, 1554, 1434, 1470, 496, 1124, 1452, -1064, -164, 144, -1060};   /* sapma << 1 */
static const int8_t k3_W1[2][16] = {{-14, 2, -12, -9, 13, 22, -68, 21, -6, 16, -6, 17, 15, -17, -2, -7}, {18, -10, 4, 1, -9, -28, 67, -12, 16, -9, 7, -17, -20, 23, -10, 10}};
static const int32_t k3_B1[2] = {-38, -303};   /* sapma << 0 */
int k3_policy_from_obs(const float *x)
{
    int32_t h0[4];
    for (int i = 0; i < 4; i++) {
        float t = (x[i] - k3_mu[i]) / k3_sd[i] * 32.0f + 0.5f;
        if (t < -128.0f) t = -128.0f; else if (t > 127.0f) t = 127.0f;   /* tamsayi sinirla: floor(sat(t)) = sat(floor(t)) */
        int32_t q = (int32_t)t; if ((float)q > t) q--;   /* floor, libm'siz */
        h0[i] = q;
    }
    int32_t h1[16];
    for (int o = 0; o < 16; o++) {
        int32_t s = 0;
        for (int k = 0; k < 4; k++) s += k3_W0[o][k] * h0[k];
        s += k3_B0[o];
        if (s < 0) s = 0;
        s = (s + 32) >> 6;
        if (s > 255) s = 255;
        h1[o] = s;
    }
    int32_t h2[2];
    for (int o = 0; o < 2; o++) {
        int32_t s = 0;
        for (int k = 0; k < 16; k++) s += k3_W1[o][k] * h1[k];
        s += k3_B1[o];
        h2[o] = s;
    }
    int best = 0;
    for (int a = 1; a < 2; a++) if (h2[a] > h2[best]) best = a;   /* esitlikte en kucuk */
    return best;
}
