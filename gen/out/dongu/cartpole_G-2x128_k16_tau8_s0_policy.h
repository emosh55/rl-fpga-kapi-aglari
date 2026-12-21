/* Otomatik uretildi: gen/gen_c.py (commit f11ca43). Elle degistirmeyin.
 * Ag: CartPole-v1 G-2x128_k16_tau8_s0  giris 4x16 bit = 2 kelime, katmanlar [128, 128], eylem 2 */
#ifndef CARTPOLE_G_2X128_K16_TAU8_S0_POLICY_H
#define CARTPOLE_G_2X128_K16_TAU8_S0_POLICY_H
#include <stdint.h>
#define D1_POLICY_D 4
#define D1_POLICY_K 16
#define D1_POLICY_W 2
#define D1_POLICY_A 2
#define D1_POLICY_NET_ID "G-2x128_k16_tau8_s0"
extern const float d1_policy_thresholds[D1_POLICY_D * D1_POLICY_K];
void d1_policy_scores(const uint32_t in[D1_POLICY_W], int s[D1_POLICY_A]);
int d1_policy(const uint32_t in[D1_POLICY_W]);
int d1_policy_from_obs(const float x[D1_POLICY_D]);
#endif
