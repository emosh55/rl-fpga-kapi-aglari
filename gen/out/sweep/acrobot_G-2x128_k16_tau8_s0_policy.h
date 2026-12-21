/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: Acrobot-v1 G-2x128_k16_tau8_s0  giris 6x16 bit = 3 kelime, katmanlar [128, 129], eylem 3 */
#ifndef ACROBOT_G_2X128_K16_TAU8_S0_POLICY_H
#define ACROBOT_G_2X128_K16_TAU8_S0_POLICY_H
#include <stdint.h>
#define N6_POLICY_D 6
#define N6_POLICY_K 16
#define N6_POLICY_W 3
#define N6_POLICY_A 3
#define N6_POLICY_NET_ID "G-2x128_k16_tau8_s0"
extern const float n6_policy_thresholds[N6_POLICY_D * N6_POLICY_K];
void n6_policy_scores(const uint32_t in[N6_POLICY_W], int s[N6_POLICY_A]);
int n6_policy(const uint32_t in[N6_POLICY_W]);
int n6_policy_from_obs(const float x[N6_POLICY_D]);
#endif
