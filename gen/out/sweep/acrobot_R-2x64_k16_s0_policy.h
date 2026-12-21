/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: Acrobot-v1 R-2x64_k16_s0  giris 6x16 bit = 3 kelime, katmanlar [64, 66], eylem 3 */
#ifndef ACROBOT_R_2X64_K16_S0_POLICY_H
#define ACROBOT_R_2X64_K16_S0_POLICY_H
#include <stdint.h>
#define N18_POLICY_D 6
#define N18_POLICY_K 16
#define N18_POLICY_W 3
#define N18_POLICY_A 3
#define N18_POLICY_NET_ID "R-2x64_k16_s0"
extern const float n18_policy_thresholds[N18_POLICY_D * N18_POLICY_K];
void n18_policy_scores(const uint32_t in[N18_POLICY_W], int s[N18_POLICY_A]);
int n18_policy(const uint32_t in[N18_POLICY_W]);
int n18_policy_from_obs(const float x[N18_POLICY_D]);
#endif
