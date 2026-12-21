/* Otomatik uretildi: gen/gen_c.py (commit 4fb5f3d). Elle degistirmeyin.
 * Ag: LunarLander-v3 G-2x128_k16_tau4_s1_st20000  giris 8x16 bit = 4 kelime, katmanlar [128, 128], eylem 4 */
#ifndef LUNARLANDER_G_2X128_K16_TAU4_S1_ST20000_POLICY_H
#define LUNARLANDER_G_2X128_K16_TAU4_S1_ST20000_POLICY_H
#include <stdint.h>
#define POLICY_D 8
#define POLICY_K 16
#define POLICY_W 4
#define POLICY_A 4
#define POLICY_NET_ID "G-2x128_k16_tau4_s1_st20000"
extern const float policy_thresholds[POLICY_D * POLICY_K];
void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A]);
int policy(const uint32_t in[POLICY_W]);
int policy_from_obs(const float x[POLICY_D]);
#endif
