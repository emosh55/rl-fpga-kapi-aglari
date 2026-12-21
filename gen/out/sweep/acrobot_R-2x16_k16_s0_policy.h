/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: Acrobot-v1 R-2x16_k16_s0  giris 6x16 bit = 3 kelime, katmanlar [16, 18], eylem 3 */
#ifndef ACROBOT_R_2X16_K16_S0_POLICY_H
#define ACROBOT_R_2X16_K16_S0_POLICY_H
#include <stdint.h>
#define N16_POLICY_D 6
#define N16_POLICY_K 16
#define N16_POLICY_W 3
#define N16_POLICY_A 3
#define N16_POLICY_NET_ID "R-2x16_k16_s0"
extern const float n16_policy_thresholds[N16_POLICY_D * N16_POLICY_K];
void n16_policy_scores(const uint32_t in[N16_POLICY_W], int s[N16_POLICY_A]);
int n16_policy(const uint32_t in[N16_POLICY_W]);
int n16_policy_from_obs(const float x[N16_POLICY_D]);
#endif
