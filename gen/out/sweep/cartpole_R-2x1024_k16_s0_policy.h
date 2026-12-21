/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: CartPole-v1 R-2x1024_k16_s0  giris 4x16 bit = 2 kelime, katmanlar [1024, 1024], eylem 2 */
#ifndef CARTPOLE_R_2X1024_K16_S0_POLICY_H
#define CARTPOLE_R_2X1024_K16_S0_POLICY_H
#include <stdint.h>
#define N15_POLICY_D 4
#define N15_POLICY_K 16
#define N15_POLICY_W 2
#define N15_POLICY_A 2
#define N15_POLICY_NET_ID "R-2x1024_k16_s0"
extern const float n15_policy_thresholds[N15_POLICY_D * N15_POLICY_K];
void n15_policy_scores(const uint32_t in[N15_POLICY_W], int s[N15_POLICY_A]);
int n15_policy(const uint32_t in[N15_POLICY_W]);
int n15_policy_from_obs(const float x[N15_POLICY_D]);
#endif
