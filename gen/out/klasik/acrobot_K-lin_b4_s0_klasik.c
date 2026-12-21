/* Otomatik uretildi: gen/gen_klasik_c.py. Acrobot-v1 K-lin_b4_s0 (bit 4). */
#include <stdint.h>
#include "k5_klasik.h"
static const float k5_mu[6] = {0.5977615118026733f, 0.002149690641090274f, 0.20145685970783234f, -0.0054397559724748135f, 0.039861708879470825f, 0.10037637501955032f};
static const float k5_sd[6] = {0.44338303804397583f, 0.6678998470306396f, 0.7047998905181885f, 0.6801698803901672f, 2.3165502548217773f, 3.4605467319488525f};
static const int8_t k5_W0[3][6] = {{0, -3, 0, 0, 1, -5}, {0, 0, 0, 0, -2, -1}, {0, 3, 0, 0, -1, 5}};
static const int32_t k5_B0[3] = {1529, -2729, 2094};   /* sapma << 0 */
int k5_policy_from_obs(const float *x)
{
    int32_t h0[6];
    for (int i = 0; i < 6; i++) {
        float t = (x[i] - k5_mu[i]) / k5_sd[i] * 32.0f + 0.5f;
        if (t < -128.0f) t = -128.0f; else if (t > 127.0f) t = 127.0f;   /* tamsayi sinirla: floor(sat(t)) = sat(floor(t)) */
        int32_t q = (int32_t)t; if ((float)q > t) q--;   /* floor, libm'siz */
        h0[i] = q;
    }
    int32_t h1[3];
    for (int o = 0; o < 3; o++) {
        int32_t s = 0;
        for (int k = 0; k < 6; k++) s += k5_W0[o][k] * h0[k];
        s = s * 32 + k5_B0[o];
        h1[o] = s;
    }
    int best = 0;
    for (int a = 1; a < 3; a++) if (h1[a] > h1[best]) best = a;   /* esitlikte en kucuk */
    return best;
}
