/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: Acrobot-v1 R-2x128_k16_s0  giris 6x16 bit = 3 kelime, katmanlar [128, 129], eylem 3 */
#ifndef ACROBOT_R_2X128_K16_S0_POLICY_H
#define ACROBOT_R_2X128_K16_S0_POLICY_H
#include <stdint.h>
#define N19_POLICY_D 6
#define N19_POLICY_K 16
#define N19_POLICY_W 3
#define N19_POLICY_A 3
#define N19_POLICY_NET_ID "R-2x128_k16_s0"
extern const float n19_policy_thresholds[N19_POLICY_D * N19_POLICY_K];
void n19_policy_scores(const uint32_t in[N19_POLICY_W], int s[N19_POLICY_A]);
int n19_policy(const uint32_t in[N19_POLICY_W]);
int n19_policy_from_obs(const float x[N19_POLICY_D]);
#endif
