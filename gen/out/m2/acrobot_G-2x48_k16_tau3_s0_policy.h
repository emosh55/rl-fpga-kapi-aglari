/* Otomatik uretildi: gen/gen_c.py (commit 8c89c92). Elle degistirmeyin.
 * Ag: Acrobot-v1 G-2x48_k16_tau3_s0  giris 6x16 bit = 3 kelime, katmanlar [48, 48], eylem 3 */
#ifndef ACROBOT_G_2X48_K16_TAU3_S0_POLICY_H
#define ACROBOT_G_2X48_K16_TAU3_S0_POLICY_H
#include <stdint.h>
#define R4_POLICY_D 6
#define R4_POLICY_K 16
#define R4_POLICY_W 3
#define R4_POLICY_A 3
#define R4_POLICY_NET_ID "G-2x48_k16_tau3_s0"
extern const float r4_policy_thresholds[R4_POLICY_D * R4_POLICY_K];
void r4_policy_scores(const uint32_t in[R4_POLICY_W], int s[R4_POLICY_A]);
int r4_policy(const uint32_t in[R4_POLICY_W]);
int r4_policy_from_obs(const float x[R4_POLICY_D]);
#endif
