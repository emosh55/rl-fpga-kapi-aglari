/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: CartPole-v1 R-2x256_k16_s0  giris 4x16 bit = 2 kelime, katmanlar [256, 256], eylem 2 */
#ifndef CARTPOLE_R_2X256_K16_S0_POLICY_H
#define CARTPOLE_R_2X256_K16_S0_POLICY_H
#include <stdint.h>
#define N13_POLICY_D 4
#define N13_POLICY_K 16
#define N13_POLICY_W 2
#define N13_POLICY_A 2
#define N13_POLICY_NET_ID "R-2x256_k16_s0"
extern const float n13_policy_thresholds[N13_POLICY_D * N13_POLICY_K];
void n13_policy_scores(const uint32_t in[N13_POLICY_W], int s[N13_POLICY_A]);
int n13_policy(const uint32_t in[N13_POLICY_W]);
int n13_policy_from_obs(const float x[N13_POLICY_D]);
#endif
