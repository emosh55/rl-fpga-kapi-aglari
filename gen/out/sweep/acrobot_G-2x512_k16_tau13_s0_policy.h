/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: Acrobot-v1 G-2x512_k16_tau13_s0  giris 6x16 bit = 3 kelime, katmanlar [512, 513], eylem 3 */
#ifndef ACROBOT_G_2X512_K16_TAU13_S0_POLICY_H
#define ACROBOT_G_2X512_K16_TAU13_S0_POLICY_H
#include <stdint.h>
#define N7_POLICY_D 6
#define N7_POLICY_K 16
#define N7_POLICY_W 3
#define N7_POLICY_A 3
#define N7_POLICY_NET_ID "G-2x512_k16_tau13_s0"
extern const float n7_policy_thresholds[N7_POLICY_D * N7_POLICY_K];
void n7_policy_scores(const uint32_t in[N7_POLICY_W], int s[N7_POLICY_A]);
int n7_policy(const uint32_t in[N7_POLICY_W]);
int n7_policy_from_obs(const float x[N7_POLICY_D]);
#endif
