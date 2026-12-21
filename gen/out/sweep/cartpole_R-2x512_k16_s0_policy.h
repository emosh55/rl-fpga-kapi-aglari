/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: CartPole-v1 R-2x512_k16_s0  giris 4x16 bit = 2 kelime, katmanlar [512, 512], eylem 2 */
#ifndef CARTPOLE_R_2X512_K16_S0_POLICY_H
#define CARTPOLE_R_2X512_K16_S0_POLICY_H
#include <stdint.h>
#define N14_POLICY_D 4
#define N14_POLICY_K 16
#define N14_POLICY_W 2
#define N14_POLICY_A 2
#define N14_POLICY_NET_ID "R-2x512_k16_s0"
extern const float n14_policy_thresholds[N14_POLICY_D * N14_POLICY_K];
void n14_policy_scores(const uint32_t in[N14_POLICY_W], int s[N14_POLICY_A]);
int n14_policy(const uint32_t in[N14_POLICY_W]);
int n14_policy_from_obs(const float x[N14_POLICY_D]);
#endif
