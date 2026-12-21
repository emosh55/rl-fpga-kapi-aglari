/* Otomatik uretildi: gen/gen_c.py (commit 2204cdc). Elle degistirmeyin.
 * Ag: Acrobot-v1 G-2x24_k8_tau1_s1  giris 6x8 bit = 2 kelime, katmanlar [24, 24], eylem 3 */
#ifndef ACROBOT_G_2X24_K8_TAU1_S1_POLICY_H
#define ACROBOT_G_2X24_K8_TAU1_S1_POLICY_H
#include <stdint.h>
#define POLICY_D 6
#define POLICY_K 8
#define POLICY_W 2
#define POLICY_A 3
#define POLICY_NET_ID "G-2x24_k8_tau1_s1"
extern const float policy_thresholds[POLICY_D * POLICY_K];
void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A]);
int policy(const uint32_t in[POLICY_W]);
int policy_from_obs(const float x[POLICY_D]);
#endif
