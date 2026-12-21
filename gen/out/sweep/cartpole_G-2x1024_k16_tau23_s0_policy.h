/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: CartPole-v1 G-2x1024_k16_tau23_s0  giris 4x16 bit = 2 kelime, katmanlar [1024, 1024], eylem 2 */
#ifndef CARTPOLE_G_2X1024_K16_TAU23_S0_POLICY_H
#define CARTPOLE_G_2X1024_K16_TAU23_S0_POLICY_H
#include <stdint.h>
#define N4_POLICY_D 4
#define N4_POLICY_K 16
#define N4_POLICY_W 2
#define N4_POLICY_A 2
#define N4_POLICY_NET_ID "G-2x1024_k16_tau23_s0"
extern const float n4_policy_thresholds[N4_POLICY_D * N4_POLICY_K];
void n4_policy_scores(const uint32_t in[N4_POLICY_W], int s[N4_POLICY_A]);
int n4_policy(const uint32_t in[N4_POLICY_W]);
int n4_policy_from_obs(const float x[N4_POLICY_D]);
#endif
