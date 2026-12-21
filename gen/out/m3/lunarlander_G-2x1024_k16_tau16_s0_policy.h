/* Otomatik uretildi: gen/gen_c.py (commit 61ef2f3). Elle degistirmeyin.
 * Ag: LunarLander-v3 G-2x1024_k16_tau16_s0  giris 8x16 bit = 4 kelime, katmanlar [1024, 1024], eylem 4 */
#ifndef LUNARLANDER_G_2X1024_K16_TAU16_S0_POLICY_H
#define LUNARLANDER_G_2X1024_K16_TAU16_S0_POLICY_H
#include <stdint.h>
#define M1_POLICY_D 8
#define M1_POLICY_K 16
#define M1_POLICY_W 4
#define M1_POLICY_A 4
#define M1_POLICY_NET_ID "G-2x1024_k16_tau16_s0"
extern const float m1_policy_thresholds[M1_POLICY_D * M1_POLICY_K];
void m1_policy_scores(const uint32_t in[M1_POLICY_W], int s[M1_POLICY_A]);
int m1_policy(const uint32_t in[M1_POLICY_W]);
int m1_policy_from_obs(const float x[M1_POLICY_D]);
#endif
