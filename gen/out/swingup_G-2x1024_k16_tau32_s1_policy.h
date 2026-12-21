/* Otomatik uretildi: gen/gen_c.py (commit 54d707e). Elle degistirmeyin.
 * Ag: CartPoleSwingUp-v0 G-2x1024_k16_tau32_s1  giris 5x16 bit = 3 kelime, katmanlar [1024, 1024], eylem 2 */
#ifndef SWINGUP_G_2X1024_K16_TAU32_S1_POLICY_H
#define SWINGUP_G_2X1024_K16_TAU32_S1_POLICY_H
#include <stdint.h>
#define POLICY_D 5
#define POLICY_K 16
#define POLICY_W 3
#define POLICY_A 2
#define POLICY_NET_ID "G-2x1024_k16_tau32_s1"
extern const float policy_thresholds[POLICY_D * POLICY_K];
void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A]);
int policy(const uint32_t in[POLICY_W]);
int policy_from_obs(const float x[POLICY_D]);
#endif
