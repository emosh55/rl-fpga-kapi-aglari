/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: Acrobot-v1 R-2x32_k16_s0  giris 6x16 bit = 3 kelime, katmanlar [32, 33], eylem 3 */
#ifndef ACROBOT_R_2X32_K16_S0_POLICY_H
#define ACROBOT_R_2X32_K16_S0_POLICY_H
#include <stdint.h>
#define N17_POLICY_D 6
#define N17_POLICY_K 16
#define N17_POLICY_W 3
#define N17_POLICY_A 3
#define N17_POLICY_NET_ID "R-2x32_k16_s0"
extern const float n17_policy_thresholds[N17_POLICY_D * N17_POLICY_K];
void n17_policy_scores(const uint32_t in[N17_POLICY_W], int s[N17_POLICY_A]);
int n17_policy(const uint32_t in[N17_POLICY_W]);
int n17_policy_from_obs(const float x[N17_POLICY_D]);
#endif
