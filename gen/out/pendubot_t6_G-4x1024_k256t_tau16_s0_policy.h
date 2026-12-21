/* Otomatik uretildi: gen/gen_c.py (commit 32afb1b). Elle degistirmeyin.
 * Ag: PendubotT6-v0 G-4x1024_k256t_tau16_s0  giris 6x256 bit = 48 kelime, katmanlar [1024, 1024, 1024, 1026], eylem 9 */
#ifndef PENDUBOT_T6_G_4X1024_K256T_TAU16_S0_POLICY_H
#define PENDUBOT_T6_G_4X1024_K256T_TAU16_S0_POLICY_H
#include <stdint.h>
#define POLICY_D 6
#define POLICY_K 256
#define POLICY_W 48
#define POLICY_A 9
#define POLICY_NET_ID "G-4x1024_k256t_tau16_s0"
extern const float policy_thresholds[POLICY_D * POLICY_K];
void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A]);
int policy(const uint32_t in[POLICY_W]);
int policy_from_obs(const float x[POLICY_D]);
#endif
