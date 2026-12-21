/* Otomatik uretildi: gen/gen_c.py (commit 61ef2f3). Elle degistirmeyin.
 * Ag: LunarLander-v3 G-2x128_k16_tau4_s0  giris 8x16 bit = 4 kelime, katmanlar [128, 128], eylem 4 */
#ifndef LUNARLANDER_G_2X128_K16_TAU4_S0_POLICY_H
#define LUNARLANDER_G_2X128_K16_TAU4_S0_POLICY_H
#include <stdint.h>
#define M2_POLICY_D 8
#define M2_POLICY_K 16
#define M2_POLICY_W 4
#define M2_POLICY_A 4
#define M2_POLICY_NET_ID "G-2x128_k16_tau4_s0"
extern const float m2_policy_thresholds[M2_POLICY_D * M2_POLICY_K];
void m2_policy_scores(const uint32_t in[M2_POLICY_W], int s[M2_POLICY_A]);
int m2_policy(const uint32_t in[M2_POLICY_W]);
int m2_policy_from_obs(const float x[M2_POLICY_D]);
#endif
