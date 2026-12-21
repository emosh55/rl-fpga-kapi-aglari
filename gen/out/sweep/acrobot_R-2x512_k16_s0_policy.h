/* Otomatik uretildi: gen/gen_c.py (commit 77f547c). Elle degistirmeyin.
 * Ag: Acrobot-v1 R-2x512_k16_s0  giris 6x16 bit = 3 kelime, katmanlar [512, 513], eylem 3 */
#ifndef ACROBOT_R_2X512_K16_S0_POLICY_H
#define ACROBOT_R_2X512_K16_S0_POLICY_H
#include <stdint.h>
#define N21_POLICY_D 6
#define N21_POLICY_K 16
#define N21_POLICY_W 3
#define N21_POLICY_A 3
#define N21_POLICY_NET_ID "R-2x512_k16_s0"
extern const float n21_policy_thresholds[N21_POLICY_D * N21_POLICY_K];
void n21_policy_scores(const uint32_t in[N21_POLICY_W], int s[N21_POLICY_A]);
int n21_policy(const uint32_t in[N21_POLICY_W]);
int n21_policy_from_obs(const float x[N21_POLICY_D]);
#endif
