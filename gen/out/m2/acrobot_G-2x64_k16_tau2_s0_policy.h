/* Otomatik uretildi: gen/gen_c.py (commit 8c89c92). Elle degistirmeyin.
 * Ag: Acrobot-v1 G-2x64_k16_tau2_s0  giris 6x16 bit = 3 kelime, katmanlar [64, 66], eylem 3 */
#ifndef ACROBOT_G_2X64_K16_TAU2_S0_POLICY_H
#define ACROBOT_G_2X64_K16_TAU2_S0_POLICY_H
#include <stdint.h>
#define R5_POLICY_D 6
#define R5_POLICY_K 16
#define R5_POLICY_W 3
#define R5_POLICY_A 3
#define R5_POLICY_NET_ID "G-2x64_k16_tau2_s0"
extern const float r5_policy_thresholds[R5_POLICY_D * R5_POLICY_K];
void r5_policy_scores(const uint32_t in[R5_POLICY_W], int s[R5_POLICY_A]);
int r5_policy(const uint32_t in[R5_POLICY_W]);
int r5_policy_from_obs(const float x[R5_POLICY_D]);
#endif
