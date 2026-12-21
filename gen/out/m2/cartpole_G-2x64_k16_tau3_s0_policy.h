/* Otomatik uretildi: gen/gen_c.py (commit 8c89c92). Elle degistirmeyin.
 * Ag: CartPole-v1 G-2x64_k16_tau3_s0  giris 4x16 bit = 2 kelime, katmanlar [64, 64], eylem 2 */
#ifndef CARTPOLE_G_2X64_K16_TAU3_S0_POLICY_H
#define CARTPOLE_G_2X64_K16_TAU3_S0_POLICY_H
#include <stdint.h>
#define R1_POLICY_D 4
#define R1_POLICY_K 16
#define R1_POLICY_W 2
#define R1_POLICY_A 2
#define R1_POLICY_NET_ID "G-2x64_k16_tau3_s0"
extern const float r1_policy_thresholds[R1_POLICY_D * R1_POLICY_K];
void r1_policy_scores(const uint32_t in[R1_POLICY_W], int s[R1_POLICY_A]);
int r1_policy(const uint32_t in[R1_POLICY_W]);
int r1_policy_from_obs(const float x[R1_POLICY_D]);
#endif
