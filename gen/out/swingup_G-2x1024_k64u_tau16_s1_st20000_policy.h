/* Otomatik uretildi: gen/gen_c.py (commit af9ca39). Elle degistirmeyin.
 * Ag: CartPoleSwingUp-v0 G-2x1024_k64u_tau16_s1_st20000  giris 5x64 bit = 10 kelime, katmanlar [1024, 1024], eylem 2 */
#ifndef SWINGUP_G_2X1024_K64U_TAU16_S1_ST20000_POLICY_H
#define SWINGUP_G_2X1024_K64U_TAU16_S1_ST20000_POLICY_H
#include <stdint.h>
#define POLICY_D 5
#define POLICY_K 64
#define POLICY_W 10
#define POLICY_A 2
#define POLICY_NET_ID "G-2x1024_k64u_tau16_s1_st20000"
extern const float policy_thresholds[POLICY_D * POLICY_K];
void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A]);
int policy(const uint32_t in[POLICY_W]);
int policy_from_obs(const float x[POLICY_D]);
#endif
