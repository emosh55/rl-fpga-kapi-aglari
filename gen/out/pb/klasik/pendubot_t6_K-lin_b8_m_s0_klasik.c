/* Otomatik uretildi: gen/gen_klasik_c.py. PendubotT6-v0 K-lin_b8_m_s0 (bit 8). */
#include <stdint.h>
#include "k0_klasik.h"
static const float k0_mu[6] = {-0.9319981932640076f, 0.06728004664182663f, 0.8448764085769653f, 0.04978138580918312f, 0.30027973651885986f, -0.6146763563156128f};
static const float k0_sd[6] = {0.5519995093345642f, 0.2775332033634186f, 0.5271073579788208f, 0.29993754625320435f, 3.5052802562713623f, 3.8360207080841064f};
static const int8_t k0_W0[9][6] = {{29, -51, -23, 47, 68, 72}, {-24, -18, 20, -15, 4, -54}, {5, -12, 7, -23, 18, 1}, {-82, 23, 52, -25, -20, -95}, {-7, -15, 22, -24, 34, 39}, {47, -24, -11, 47, 53, 77}, {-27, 18, -11, -33, -34, -57}, {62, 13, 26, 13, -54, -41}, {-7, 33, -40, -29, -66, -5}};
static const int32_t k0_B0[9] = {-1861, -2252, -3963, 1842, -4725, 2250, -5492, -1667, -3730};   /* sapma << 0 */
int k0_policy_from_obs(const float *x)
{
    int32_t h0[6];
    for (int i = 0; i < 6; i++) {
        float t = (x[i] - k0_mu[i]) / k0_sd[i] * 32.0f + 0.5f;
        if (t < -128.0f) t = -128.0f; else if (t > 127.0f) t = 127.0f;   /* tamsayi sinirla: floor(sat(t)) = sat(floor(t)) */
        int32_t q = (int32_t)t; if ((float)q > t) q--;   /* floor, libm'siz */
        h0[i] = q;
    }
    int32_t h1[9];
    for (int o = 0; o < 9; o++) {
        int32_t s = 0;
        for (int k = 0; k < 6; k++) s += k0_W0[o][k] * h0[k];
        s = s * 2 + k0_B0[o];
        h1[o] = s;
    }
    int best = 0;
    for (int a = 1; a < 9; a++) if (h1[a] > h1[best]) best = a;   /* esitlikte en kucuk */
    return best;
}
