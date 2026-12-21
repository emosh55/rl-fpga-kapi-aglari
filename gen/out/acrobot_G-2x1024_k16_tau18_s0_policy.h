/* Otomatik uretildi: gen/gen_c.py (commit d0012b0). Elle degistirmeyin.
 * Ag: Acrobot-v1 G-2x1024_k16_tau18_s0  giris 6x16 bit = 3 kelime, katmanlar [1024, 1026], eylem 3 */
#ifndef ACROBOT_G_2X1024_K16_TAU18_S0_POLICY_H
#define ACROBOT_G_2X1024_K16_TAU18_S0_POLICY_H
#include <stdint.h>
#define POLICY_D 6
#define POLICY_K 16
#define POLICY_W 3
#define POLICY_A 3
#define POLICY_NET_ID "G-2x1024_k16_tau18_s0"
extern const float policy_thresholds[POLICY_D * POLICY_K];
void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A]);
int policy(const uint32_t in[POLICY_W]);
int policy_from_obs(const float x[POLICY_D]);
#endif
