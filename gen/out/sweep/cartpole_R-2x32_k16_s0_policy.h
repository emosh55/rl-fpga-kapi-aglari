/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: CartPole-v1 R-2x32_k16_s0  giris 4x16 bit = 2 kelime, katmanlar [32, 32], eylem 2 */
#ifndef CARTPOLE_R_2X32_K16_S0_POLICY_H
#define CARTPOLE_R_2X32_K16_S0_POLICY_H
#include <stdint.h>
#define N10_POLICY_D 4
#define N10_POLICY_K 16
#define N10_POLICY_W 2
#define N10_POLICY_A 2
#define N10_POLICY_NET_ID "R-2x32_k16_s0"
extern const float n10_policy_thresholds[N10_POLICY_D * N10_POLICY_K];
void n10_policy_scores(const uint32_t in[N10_POLICY_W], int s[N10_POLICY_A]);
int n10_policy(const uint32_t in[N10_POLICY_W]);
int n10_policy_from_obs(const float x[N10_POLICY_D]);
#endif
