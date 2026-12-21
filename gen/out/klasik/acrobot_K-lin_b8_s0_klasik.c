/* Otomatik uretildi: gen/gen_klasik_c.py. Acrobot-v1 K-lin_b8_s0 (bit 8). */
#include <stdint.h>
#include "k6_klasik.h"
static const float k6_mu[6] = {0.5977615118026733f, 0.002149690641090274f, 0.20145685970783234f, -0.0054397559724748135f, 0.039861708879470825f, 0.10037637501955032f};
static const float k6_sd[6] = {0.44338303804397583f, 0.6678998470306396f, 0.7047998905181885f, 0.6801698803901672f, 2.3165502548217773f, 3.4605467319488525f};
static const int8_t k6_W0[3][6] = {{3, -44, 2, -4, 17, -83}, {-2, 4, 0, 5, -36, -22}, {-4, 41, 3, 3, -14, 81}};
static const int32_t k6_B0[3] = {1477, -2640, 2063};   /* sapma << 0 */
int k6_policy_from_obs(const float *x)
{
    int32_t h0[6];
    for (int i = 0; i < 6; i++) {
        float t = (x[i] - k6_mu[i]) / k6_sd[i] * 32.0f + 0.5f;
        if (t < -128.0f) t = -128.0f; else if (t > 127.0f) t = 127.0f;   /* tamsayi sinirla: floor(sat(t)) = sat(floor(t)) */
        int32_t q = (int32_t)t; if ((float)q > t) q--;   /* floor, libm'siz */
        h0[i] = q;
    }
    int32_t h1[3];
    for (int o = 0; o < 3; o++) {
        int32_t s = 0;
        for (int k = 0; k < 6; k++) s += k6_W0[o][k] * h0[k];
        s = s * 2 + k6_B0[o];
        h1[o] = s;
    }
    int best = 0;
    for (int a = 1; a < 3; a++) if (h1[a] > h1[best]) best = a;   /* esitlikte en kucuk */
    return best;
}
