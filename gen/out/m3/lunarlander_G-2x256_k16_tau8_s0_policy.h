/* Otomatik uretildi: gen/gen_c.py (commit 61ef2f3). Elle degistirmeyin.
 * Ag: LunarLander-v3 G-2x256_k16_tau8_s0  giris 8x16 bit = 4 kelime, katmanlar [256, 256], eylem 4 */
#ifndef LUNARLANDER_G_2X256_K16_TAU8_S0_POLICY_H
#define LUNARLANDER_G_2X256_K16_TAU8_S0_POLICY_H
#include <stdint.h>
#define M0_POLICY_D 8
#define M0_POLICY_K 16
#define M0_POLICY_W 4
#define M0_POLICY_A 4
#define M0_POLICY_NET_ID "G-2x256_k16_tau8_s0"
extern const float m0_policy_thresholds[M0_POLICY_D * M0_POLICY_K];
void m0_policy_scores(const uint32_t in[M0_POLICY_W], int s[M0_POLICY_A]);
int m0_policy(const uint32_t in[M0_POLICY_W]);
int m0_policy_from_obs(const float x[M0_POLICY_D]);
#endif
