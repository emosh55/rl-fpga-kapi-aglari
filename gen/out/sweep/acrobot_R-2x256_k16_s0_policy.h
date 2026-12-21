/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: Acrobot-v1 R-2x256_k16_s0  giris 6x16 bit = 3 kelime, katmanlar [256, 258], eylem 3 */
#ifndef ACROBOT_R_2X256_K16_S0_POLICY_H
#define ACROBOT_R_2X256_K16_S0_POLICY_H
#include <stdint.h>
#define N20_POLICY_D 6
#define N20_POLICY_K 16
#define N20_POLICY_W 3
#define N20_POLICY_A 3
#define N20_POLICY_NET_ID "R-2x256_k16_s0"
extern const float n20_policy_thresholds[N20_POLICY_D * N20_POLICY_K];
void n20_policy_scores(const uint32_t in[N20_POLICY_W], int s[N20_POLICY_A]);
int n20_policy(const uint32_t in[N20_POLICY_W]);
int n20_policy_from_obs(const float x[N20_POLICY_D]);
#endif
