/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: Acrobot-v1 G-2x1024_k16_tau18_s0  giris 6x16 bit = 3 kelime, katmanlar [1024, 1026], eylem 3 */
#ifndef ACROBOT_G_2X1024_K16_TAU18_S0_POLICY_H
#define ACROBOT_G_2X1024_K16_TAU18_S0_POLICY_H
#include <stdint.h>
#define N8_POLICY_D 6
#define N8_POLICY_K 16
#define N8_POLICY_W 3
#define N8_POLICY_A 3
#define N8_POLICY_NET_ID "G-2x1024_k16_tau18_s0"
extern const float n8_policy_thresholds[N8_POLICY_D * N8_POLICY_K];
void n8_policy_scores(const uint32_t in[N8_POLICY_W], int s[N8_POLICY_A]);
int n8_policy(const uint32_t in[N8_POLICY_W]);
int n8_policy_from_obs(const float x[N8_POLICY_D]);
#endif
