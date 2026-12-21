/* Otomatik uretildi: gen/gen_c.py (commit 8c89c92). Elle degistirmeyin.
 * Ag: CartPole-v1 G-2x128_k16_tau2_s0  giris 4x16 bit = 2 kelime, katmanlar [128, 128], eylem 2 */
#ifndef CARTPOLE_G_2X128_K16_TAU2_S0_POLICY_H
#define CARTPOLE_G_2X128_K16_TAU2_S0_POLICY_H
#include <stdint.h>
#define R2_POLICY_D 4
#define R2_POLICY_K 16
#define R2_POLICY_W 2
#define R2_POLICY_A 2
#define R2_POLICY_NET_ID "G-2x128_k16_tau2_s0"
extern const float r2_policy_thresholds[R2_POLICY_D * R2_POLICY_K];
void r2_policy_scores(const uint32_t in[R2_POLICY_W], int s[R2_POLICY_A]);
int r2_policy(const uint32_t in[R2_POLICY_W]);
int r2_policy_from_obs(const float x[R2_POLICY_D]);
#endif
