/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: CartPole-v1 G-2x32_k16_tau4_s0  giris 4x16 bit = 2 kelime, katmanlar [32, 32], eylem 2 */
#ifndef CARTPOLE_G_2X32_K16_TAU4_S0_POLICY_H
#define CARTPOLE_G_2X32_K16_TAU4_S0_POLICY_H
#include <stdint.h>
#define N0_POLICY_D 4
#define N0_POLICY_K 16
#define N0_POLICY_W 2
#define N0_POLICY_A 2
#define N0_POLICY_NET_ID "G-2x32_k16_tau4_s0"
extern const float n0_policy_thresholds[N0_POLICY_D * N0_POLICY_K];
void n0_policy_scores(const uint32_t in[N0_POLICY_W], int s[N0_POLICY_A]);
int n0_policy(const uint32_t in[N0_POLICY_W]);
int n0_policy_from_obs(const float x[N0_POLICY_D]);
#endif
