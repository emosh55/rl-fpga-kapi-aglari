/* Otomatik uretildi: gen/gen_klasik_c.py. CartPoleSwingUp-v0 K-16_b8_s0 (bit 8). */
#include <stdint.h>
#include "k0_klasik.h"
static const float k0_mu[5] = {-1.5369237661361694f, -0.15357665717601776f, 0.7783607840538025f, 0.019063785672187805f, 0.3145129382610321f};
static const float k0_sd[5] = {0.3331334590911865f, 0.8517786264419556f, 0.5535492300987244f, 0.29549440741539f, 1.675661563873291f};
static const int8_t k0_W0[16][5] = {{2, -28, -12, -42, 3}, {-18, -41, 41, 19, 2}, {-19, -43, -1, -43, -3}, {-17, -28, -43, -18, -22}, {5, -28, 18, 44, -22}, {13, 17, -19, 26, 21}, {2, 3, 31, 16, 27}, {-41, -32, 28, -31, 13}, {-24, -32, 64, -40, -89}, {27, 27, 45, 20, -6}, {13, -4, -5, 43, -45}, {10, -16, -3, -24, -21}, {20, -8, 8, -31, -35}, {16, 23, 32, 53, -20}, {-28, -33, 42, -45, -71}, {-5, -31, -41, -5, -4}};
static const int32_t k0_B0[16] = {37, -35, -797, -1367, 1161, 92, 1445, -82, -840, -1258, -465, -1718, -616, 16, -550, -1035};   /* sapma << 0 */
static const int8_t k0_W1[2][16] = {{23, -37, -39, -75, 40, 28, -29, 23, 110, 63, 38, 108, 53, -50, 74, -35}, {-24, 39, 33, 76, -36, -22, 23, -33, -99, -68, -38, -107, -60, 50, -79, 25}};
static const int32_t k0_B1[2] = {-1251, 1060};   /* sapma << 0 */
int k0_policy_from_obs(const float *x)
{
    int32_t h0[5];
    for (int i = 0; i < 5; i++) {
        float t = (x[i] - k0_mu[i]) / k0_sd[i] * 32.0f + 0.5f;
        if (t < -128.0f) t = -128.0f; else if (t > 127.0f) t = 127.0f;   /* tamsayi sinirla: floor(sat(t)) = sat(floor(t)) */
        int32_t q = (int32_t)t; if ((float)q > t) q--;   /* floor, libm'siz */
        h0[i] = q;
    }
    int32_t h1[16];
    for (int o = 0; o < 16; o++) {
        int32_t s = 0;
        for (int k = 0; k < 5; k++) s += k0_W0[o][k] * h0[k];
        s += k0_B0[o];
        if (s < 0) s = 0;
        s = (s + 32) >> 6;
        if (s > 255) s = 255;
        h1[o] = s;
    }
    int32_t h2[2];
    for (int o = 0; o < 2; o++) {
        int32_t s = 0;
        for (int k = 0; k < 16; k++) s += k0_W1[o][k] * h1[k];
        s = s * 2 + k0_B1[o];
        h2[o] = s;
    }
    int best = 0;
    for (int a = 1; a < 2; a++) if (h2[a] > h2[best]) best = a;   /* esitlikte en kucuk */
    return best;
}
