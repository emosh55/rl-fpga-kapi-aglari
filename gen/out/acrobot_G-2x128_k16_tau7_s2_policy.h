/* Otomatik uretildi: gen/gen_c.py (commit d0012b0). Elle degistirmeyin.
 * Ag: Acrobot-v1 G-2x128_k16_tau7_s2  giris 6x16 bit = 3 kelime, katmanlar [128, 129], eylem 3 */
#ifndef ACROBOT_G_2X128_K16_TAU7_S2_POLICY_H
#define ACROBOT_G_2X128_K16_TAU7_S2_POLICY_H
#include <stdint.h>
#define POLICY_D 6
#define POLICY_K 16
#define POLICY_W 3
#define POLICY_A 3
#define POLICY_NET_ID "G-2x128_k16_tau7_s2"
extern const float policy_thresholds[POLICY_D * POLICY_K];
void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A]);
int policy(const uint32_t in[POLICY_W]);
int policy_from_obs(const float x[POLICY_D]);
#endif
