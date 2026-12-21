/* Otomatik uretildi: gen/gen_c.py (commit 8c89c92). Elle degistirmeyin.
 * Ag: Acrobot-v1 G-2x128_k16_tau8_s0  giris 6x16 bit = 3 kelime, katmanlar [128, 129], eylem 3 */
#ifndef ACROBOT_G_2X128_K16_TAU8_S0_POLICY_H
#define ACROBOT_G_2X128_K16_TAU8_S0_POLICY_H
#include <stdint.h>
#define Q1_POLICY_D 6
#define Q1_POLICY_K 16
#define Q1_POLICY_W 3
#define Q1_POLICY_A 3
#define Q1_POLICY_NET_ID "G-2x128_k16_tau8_s0"
extern const float q1_policy_thresholds[Q1_POLICY_D * Q1_POLICY_K];
void q1_policy_scores(const uint32_t in[Q1_POLICY_W], int s[Q1_POLICY_A]);
int q1_policy(const uint32_t in[Q1_POLICY_W]);
int q1_policy_from_obs(const float x[Q1_POLICY_D]);
#endif
