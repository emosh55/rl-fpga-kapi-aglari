/* Otomatik uretildi: gen/gen_c.py (commit 2204cdc). Elle degistirmeyin.
 * Ag: LunarLander-v3 G-2x256_k32_tau16_s2  giris 8x32 bit = 8 kelime, katmanlar [256, 256], eylem 4 */
#ifndef LUNARLANDER_G_2X256_K32_TAU16_S2_POLICY_H
#define LUNARLANDER_G_2X256_K32_TAU16_S2_POLICY_H
#include <stdint.h>
#define POLICY_D 8
#define POLICY_K 32
#define POLICY_W 8
#define POLICY_A 4
#define POLICY_NET_ID "G-2x256_k32_tau16_s2"
extern const float policy_thresholds[POLICY_D * POLICY_K];
void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A]);
int policy(const uint32_t in[POLICY_W]);
int policy_from_obs(const float x[POLICY_D]);
#endif
