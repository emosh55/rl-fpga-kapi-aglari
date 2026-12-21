/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: CartPole-v1 G-2x128_k16_tau8_s0  giris 4x16 bit = 2 kelime, katmanlar [128, 128], eylem 2 */
#ifndef CARTPOLE_G_2X128_K16_TAU8_S0_POLICY_H
#define CARTPOLE_G_2X128_K16_TAU8_S0_POLICY_H
#include <stdint.h>
#define N2_POLICY_D 4
#define N2_POLICY_K 16
#define N2_POLICY_W 2
#define N2_POLICY_A 2
#define N2_POLICY_NET_ID "G-2x128_k16_tau8_s0"
extern const float n2_policy_thresholds[N2_POLICY_D * N2_POLICY_K];
void n2_policy_scores(const uint32_t in[N2_POLICY_W], int s[N2_POLICY_A]);
int n2_policy(const uint32_t in[N2_POLICY_W]);
int n2_policy_from_obs(const float x[N2_POLICY_D]);
#endif
