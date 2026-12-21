/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: CartPole-v1 R-2x128_k16_s0  giris 4x16 bit = 2 kelime, katmanlar [128, 128], eylem 2 */
#ifndef CARTPOLE_R_2X128_K16_S0_POLICY_H
#define CARTPOLE_R_2X128_K16_S0_POLICY_H
#include <stdint.h>
#define N12_POLICY_D 4
#define N12_POLICY_K 16
#define N12_POLICY_W 2
#define N12_POLICY_A 2
#define N12_POLICY_NET_ID "R-2x128_k16_s0"
extern const float n12_policy_thresholds[N12_POLICY_D * N12_POLICY_K];
void n12_policy_scores(const uint32_t in[N12_POLICY_W], int s[N12_POLICY_A]);
int n12_policy(const uint32_t in[N12_POLICY_W]);
int n12_policy_from_obs(const float x[N12_POLICY_D]);
#endif
