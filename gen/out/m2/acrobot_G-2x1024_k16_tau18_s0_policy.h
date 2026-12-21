/* Otomatik uretildi: gen/gen_c.py (commit 8c89c92). Elle degistirmeyin.
 * Ag: Acrobot-v1 G-2x1024_k16_tau18_s0  giris 6x16 bit = 3 kelime, katmanlar [1024, 1026], eylem 3 */
#ifndef ACROBOT_G_2X1024_K16_TAU18_S0_POLICY_H
#define ACROBOT_G_2X1024_K16_TAU18_S0_POLICY_H
#include <stdint.h>
#define Q3_POLICY_D 6
#define Q3_POLICY_K 16
#define Q3_POLICY_W 3
#define Q3_POLICY_A 3
#define Q3_POLICY_NET_ID "G-2x1024_k16_tau18_s0"
extern const float q3_policy_thresholds[Q3_POLICY_D * Q3_POLICY_K];
void q3_policy_scores(const uint32_t in[Q3_POLICY_W], int s[Q3_POLICY_A]);
int q3_policy(const uint32_t in[Q3_POLICY_W]);
int q3_policy_from_obs(const float x[Q3_POLICY_D]);
#endif
