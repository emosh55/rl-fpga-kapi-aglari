/* Otomatik uretildi: gen/gen_c.py (commit 8c89c92). Elle degistirmeyin.
 * Ag: CartPole-v1 G-2x128_k16_tau8_s0  giris 4x16 bit = 2 kelime, katmanlar [128, 128], eylem 2 */
#ifndef CARTPOLE_G_2X128_K16_TAU8_S0_POLICY_H
#define CARTPOLE_G_2X128_K16_TAU8_S0_POLICY_H
#include <stdint.h>
#define Q0_POLICY_D 4
#define Q0_POLICY_K 16
#define Q0_POLICY_W 2
#define Q0_POLICY_A 2
#define Q0_POLICY_NET_ID "G-2x128_k16_tau8_s0"
extern const float q0_policy_thresholds[Q0_POLICY_D * Q0_POLICY_K];
void q0_policy_scores(const uint32_t in[Q0_POLICY_W], int s[Q0_POLICY_A]);
int q0_policy(const uint32_t in[Q0_POLICY_W]);
int q0_policy_from_obs(const float x[Q0_POLICY_D]);
#endif
