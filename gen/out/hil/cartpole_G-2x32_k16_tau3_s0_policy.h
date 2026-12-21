/* Otomatik uretildi: gen/gen_c.py (commit 3b39607). Elle degistirmeyin.
 * Ag: CartPole-v1 G-2x32_k16_tau3_s0  giris 4x16 bit = 2 kelime, katmanlar [32, 32], eylem 2 */
#ifndef CARTPOLE_G_2X32_K16_TAU3_S0_POLICY_H
#define CARTPOLE_G_2X32_K16_TAU3_S0_POLICY_H
#include <stdint.h>
#define Q1_POLICY_D 4
#define Q1_POLICY_K 16
#define Q1_POLICY_W 2
#define Q1_POLICY_A 2
#define Q1_POLICY_NET_ID "G-2x32_k16_tau3_s0"
extern const float q1_policy_thresholds[Q1_POLICY_D * Q1_POLICY_K];
void q1_policy_scores(const uint32_t in[Q1_POLICY_W], int s[Q1_POLICY_A]);
int q1_policy(const uint32_t in[Q1_POLICY_W]);
int q1_policy_from_obs(const float x[Q1_POLICY_D]);
#endif
