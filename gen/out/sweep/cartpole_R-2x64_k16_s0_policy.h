/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: CartPole-v1 R-2x64_k16_s0  giris 4x16 bit = 2 kelime, katmanlar [64, 64], eylem 2 */
#ifndef CARTPOLE_R_2X64_K16_S0_POLICY_H
#define CARTPOLE_R_2X64_K16_S0_POLICY_H
#include <stdint.h>
#define N11_POLICY_D 4
#define N11_POLICY_K 16
#define N11_POLICY_W 2
#define N11_POLICY_A 2
#define N11_POLICY_NET_ID "R-2x64_k16_s0"
extern const float n11_policy_thresholds[N11_POLICY_D * N11_POLICY_K];
void n11_policy_scores(const uint32_t in[N11_POLICY_W], int s[N11_POLICY_A]);
int n11_policy(const uint32_t in[N11_POLICY_W]);
int n11_policy_from_obs(const float x[N11_POLICY_D]);
#endif
