/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: CartPole-v1 G-2x64_k16_tau6_s0  giris 4x16 bit = 2 kelime, katmanlar [64, 64], eylem 2 */
#ifndef CARTPOLE_G_2X64_K16_TAU6_S0_POLICY_H
#define CARTPOLE_G_2X64_K16_TAU6_S0_POLICY_H
#include <stdint.h>
#define N1_POLICY_D 4
#define N1_POLICY_K 16
#define N1_POLICY_W 2
#define N1_POLICY_A 2
#define N1_POLICY_NET_ID "G-2x64_k16_tau6_s0"
extern const float n1_policy_thresholds[N1_POLICY_D * N1_POLICY_K];
void n1_policy_scores(const uint32_t in[N1_POLICY_W], int s[N1_POLICY_A]);
int n1_policy(const uint32_t in[N1_POLICY_W]);
int n1_policy_from_obs(const float x[N1_POLICY_D]);
#endif
