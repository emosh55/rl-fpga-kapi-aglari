/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: CartPole-v1 G-2x512_k16_tau16_s0  giris 4x16 bit = 2 kelime, katmanlar [512, 512], eylem 2 */
#ifndef CARTPOLE_G_2X512_K16_TAU16_S0_POLICY_H
#define CARTPOLE_G_2X512_K16_TAU16_S0_POLICY_H
#include <stdint.h>
#define N3_POLICY_D 4
#define N3_POLICY_K 16
#define N3_POLICY_W 2
#define N3_POLICY_A 2
#define N3_POLICY_NET_ID "G-2x512_k16_tau16_s0"
extern const float n3_policy_thresholds[N3_POLICY_D * N3_POLICY_K];
void n3_policy_scores(const uint32_t in[N3_POLICY_W], int s[N3_POLICY_A]);
int n3_policy(const uint32_t in[N3_POLICY_W]);
int n3_policy_from_obs(const float x[N3_POLICY_D]);
#endif
