/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: CartPole-v1 R-2x16_k16_s0  giris 4x16 bit = 2 kelime, katmanlar [16, 16], eylem 2 */
#ifndef CARTPOLE_R_2X16_K16_S0_POLICY_H
#define CARTPOLE_R_2X16_K16_S0_POLICY_H
#include <stdint.h>
#define N9_POLICY_D 4
#define N9_POLICY_K 16
#define N9_POLICY_W 2
#define N9_POLICY_A 2
#define N9_POLICY_NET_ID "R-2x16_k16_s0"
extern const float n9_policy_thresholds[N9_POLICY_D * N9_POLICY_K];
void n9_policy_scores(const uint32_t in[N9_POLICY_W], int s[N9_POLICY_A]);
int n9_policy(const uint32_t in[N9_POLICY_W]);
int n9_policy_from_obs(const float x[N9_POLICY_D]);
#endif
