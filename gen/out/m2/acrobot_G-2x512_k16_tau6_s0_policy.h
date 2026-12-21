/* Otomatik uretildi: gen/gen_c.py (commit 8c89c92). Elle degistirmeyin.
 * Ag: Acrobot-v1 G-2x512_k16_tau6_s0  giris 6x16 bit = 3 kelime, katmanlar [512, 513], eylem 3 */
#ifndef ACROBOT_G_2X512_K16_TAU6_S0_POLICY_H
#define ACROBOT_G_2X512_K16_TAU6_S0_POLICY_H
#include <stdint.h>
#define R7_POLICY_D 6
#define R7_POLICY_K 16
#define R7_POLICY_W 3
#define R7_POLICY_A 3
#define R7_POLICY_NET_ID "G-2x512_k16_tau6_s0"
extern const float r7_policy_thresholds[R7_POLICY_D * R7_POLICY_K];
void r7_policy_scores(const uint32_t in[R7_POLICY_W], int s[R7_POLICY_A]);
int r7_policy(const uint32_t in[R7_POLICY_W]);
int r7_policy_from_obs(const float x[R7_POLICY_D]);
#endif
