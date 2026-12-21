/* Otomatik uretildi: gen/gen_c.py (commit 54d707e). Elle degistirmeyin.
 * Ag: CartPoleSwingUp-v0 G-2x128_k16_tau4_s0  giris 5x16 bit = 3 kelime, katmanlar [128, 128], eylem 2 */
#ifndef SWINGUP_G_2X128_K16_TAU4_S0_POLICY_H
#define SWINGUP_G_2X128_K16_TAU4_S0_POLICY_H
#include <stdint.h>
#define POLICY_D 5
#define POLICY_K 16
#define POLICY_W 3
#define POLICY_A 2
#define POLICY_NET_ID "G-2x128_k16_tau4_s0"
extern const float policy_thresholds[POLICY_D * POLICY_K];
void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A]);
int policy(const uint32_t in[POLICY_W]);
int policy_from_obs(const float x[POLICY_D]);
#endif
