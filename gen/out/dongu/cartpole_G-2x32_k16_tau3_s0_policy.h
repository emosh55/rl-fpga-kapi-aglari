/* Otomatik uretildi: gen/gen_c.py (commit f11ca43). Elle degistirmeyin.
 * Ag: CartPole-v1 G-2x32_k16_tau3_s0  giris 4x16 bit = 2 kelime, katmanlar [32, 32], eylem 2 */
#ifndef CARTPOLE_G_2X32_K16_TAU3_S0_POLICY_H
#define CARTPOLE_G_2X32_K16_TAU3_S0_POLICY_H
#include <stdint.h>
#define D0_POLICY_D 4
#define D0_POLICY_K 16
#define D0_POLICY_W 2
#define D0_POLICY_A 2
#define D0_POLICY_NET_ID "G-2x32_k16_tau3_s0"
extern const float d0_policy_thresholds[D0_POLICY_D * D0_POLICY_K];
void d0_policy_scores(const uint32_t in[D0_POLICY_W], int s[D0_POLICY_A]);
int d0_policy(const uint32_t in[D0_POLICY_W]);
int d0_policy_from_obs(const float x[D0_POLICY_D]);
#endif
