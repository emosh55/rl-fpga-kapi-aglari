/* Otomatik uretildi: gen/gen_c.py (commit 61ef2f3). Elle degistirmeyin.
 * Ag: LunarLander-v3 G-2x512_k16_tau8_s0  giris 8x16 bit = 4 kelime, katmanlar [512, 512], eylem 4 */
#ifndef LUNARLANDER_G_2X512_K16_TAU8_S0_POLICY_H
#define LUNARLANDER_G_2X512_K16_TAU8_S0_POLICY_H
#include <stdint.h>
#define M4_POLICY_D 8
#define M4_POLICY_K 16
#define M4_POLICY_W 4
#define M4_POLICY_A 4
#define M4_POLICY_NET_ID "G-2x512_k16_tau8_s0"
extern const float m4_policy_thresholds[M4_POLICY_D * M4_POLICY_K];
void m4_policy_scores(const uint32_t in[M4_POLICY_W], int s[M4_POLICY_A]);
int m4_policy(const uint32_t in[M4_POLICY_W]);
int m4_policy_from_obs(const float x[M4_POLICY_D]);
#endif
