/* Otomatik uretildi: gen/gen_klasik_c.py. LunarLander-v3 K-lin_b8_s0 (bit 8). */
#include <stdint.h>
#include "k11_klasik.h"
static const float k11_mu[8] = {-0.008506808429956436f, 0.48068612813949585f, 0.006351339630782604f, -0.19086144864559174f, -0.0019885487854480743f, -0.00017070205649361014f, 0.22779999673366547f, 0.2662000060081482f};
static const float k11_sd[8] = {0.16725733876228333f, 0.47248613834381104f, 0.18974705040454865f, 0.14059080183506012f, 0.09719007462263107f, 0.08368290215730667f, 0.41935402154922485f, 0.44201698899269104f};
static const int8_t k11_W0[4][8] = {{-2, 25, -2, 63, 4, -4, 25, -18}, {27, 6, 45, 1, -45, -24, 15, -3}, {-3, -40, -1, -94, 4, 12, -38, 37}, {-20, 4, -36, 35, 39, 17, -17, -3}};
static const int32_t k11_B0[4] = {895, 118, -968, 288};   /* sapma << 0 */
int k11_policy_from_obs(const float *x)
{
    int32_t h0[8];
    for (int i = 0; i < 8; i++) {
        float t = (x[i] - k11_mu[i]) / k11_sd[i] * 32.0f + 0.5f;
        if (t < -128.0f) t = -128.0f; else if (t > 127.0f) t = 127.0f;   /* tamsayi sinirla: floor(sat(t)) = sat(floor(t)) */
        int32_t q = (int32_t)t; if ((float)q > t) q--;   /* floor, libm'siz */
        h0[i] = q;
    }
    int32_t h1[4];
    for (int o = 0; o < 4; o++) {
        int32_t s = 0;
        for (int k = 0; k < 8; k++) s += k11_W0[o][k] * h0[k];
        s += k11_B0[o];
        h1[o] = s;
    }
    int best = 0;
    for (int a = 1; a < 4; a++) if (h1[a] > h1[best]) best = a;   /* esitlikte en kucuk */
    return best;
}
