/* Otomatik uretildi: gen/gen_c.py (commit 8c89c92). Elle degistirmeyin.
 * Ag: Acrobot-v1 G-2x128_k16_tau2_s0  giris 6x16 bit = 3 kelime, katmanlar [128, 129], eylem 3 */
#ifndef ACROBOT_G_2X128_K16_TAU2_S0_POLICY_H
#define ACROBOT_G_2X128_K16_TAU2_S0_POLICY_H
#include <stdint.h>
#define R6_POLICY_D 6
#define R6_POLICY_K 16
#define R6_POLICY_W 3
#define R6_POLICY_A 3
#define R6_POLICY_NET_ID "G-2x128_k16_tau2_s0"
extern const float r6_policy_thresholds[R6_POLICY_D * R6_POLICY_K];
void r6_policy_scores(const uint32_t in[R6_POLICY_W], int s[R6_POLICY_A]);
int r6_policy(const uint32_t in[R6_POLICY_W]);
int r6_policy_from_obs(const float x[R6_POLICY_D]);
#endif
