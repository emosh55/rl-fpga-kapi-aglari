/* Otomatik uretildi: gen/gen_c.py (commit 8c89c92). Elle degistirmeyin.
 * Ag: CartPole-v1 G-2x1024_k16_tau23_s0  giris 4x16 bit = 2 kelime, katmanlar [1024, 1024], eylem 2 */
#ifndef CARTPOLE_G_2X1024_K16_TAU23_S0_POLICY_H
#define CARTPOLE_G_2X1024_K16_TAU23_S0_POLICY_H
#include <stdint.h>
#define Q2_POLICY_D 4
#define Q2_POLICY_K 16
#define Q2_POLICY_W 2
#define Q2_POLICY_A 2
#define Q2_POLICY_NET_ID "G-2x1024_k16_tau23_s0"
extern const float q2_policy_thresholds[Q2_POLICY_D * Q2_POLICY_K];
void q2_policy_scores(const uint32_t in[Q2_POLICY_W], int s[Q2_POLICY_A]);
int q2_policy(const uint32_t in[Q2_POLICY_W]);
int q2_policy_from_obs(const float x[Q2_POLICY_D]);
#endif
