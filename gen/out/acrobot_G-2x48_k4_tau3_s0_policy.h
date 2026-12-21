/* Otomatik uretildi: gen/gen_c.py (commit 2204cdc). Elle degistirmeyin.
 * Ag: Acrobot-v1 G-2x48_k4_tau3_s0  giris 6x4 bit = 1 kelime, katmanlar [48, 48], eylem 3 */
#ifndef ACROBOT_G_2X48_K4_TAU3_S0_POLICY_H
#define ACROBOT_G_2X48_K4_TAU3_S0_POLICY_H
#include <stdint.h>
#define POLICY_D 6
#define POLICY_K 4
#define POLICY_W 1
#define POLICY_A 3
#define POLICY_NET_ID "G-2x48_k4_tau3_s0"
extern const float policy_thresholds[POLICY_D * POLICY_K];
void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A]);
int policy(const uint32_t in[POLICY_W]);
int policy_from_obs(const float x[POLICY_D]);
#endif
