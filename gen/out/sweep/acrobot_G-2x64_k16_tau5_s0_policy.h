/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: Acrobot-v1 G-2x64_k16_tau5_s0  giris 6x16 bit = 3 kelime, katmanlar [64, 66], eylem 3 */
#ifndef ACROBOT_G_2X64_K16_TAU5_S0_POLICY_H
#define ACROBOT_G_2X64_K16_TAU5_S0_POLICY_H
#include <stdint.h>
#define N5_POLICY_D 6
#define N5_POLICY_K 16
#define N5_POLICY_W 3
#define N5_POLICY_A 3
#define N5_POLICY_NET_ID "G-2x64_k16_tau5_s0"
extern const float n5_policy_thresholds[N5_POLICY_D * N5_POLICY_K];
void n5_policy_scores(const uint32_t in[N5_POLICY_W], int s[N5_POLICY_A]);
int n5_policy(const uint32_t in[N5_POLICY_W]);
int n5_policy_from_obs(const float x[N5_POLICY_D]);
#endif
