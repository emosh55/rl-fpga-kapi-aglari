/* Otomatik uretildi: gen/gen_c.py (commit 8ea8936). Elle degistirmeyin.
 * Ag: CartPole-v1 G-2x128_k16_tau1_s2  giris 4x16 bit = 2 kelime, katmanlar [128, 128], eylem 2 */
#ifndef CARTPOLE_G_2X128_K16_TAU1_S2_POLICY_H
#define CARTPOLE_G_2X128_K16_TAU1_S2_POLICY_H
#include <stdint.h>
#define POLICY_D 4
#define POLICY_K 16
#define POLICY_W 2
#define POLICY_A 2
#define POLICY_NET_ID "G-2x128_k16_tau1_s2"
extern const float policy_thresholds[POLICY_D * POLICY_K];
void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A]);
int policy(const uint32_t in[POLICY_W]);
int policy_from_obs(const float x[POLICY_D]);
#endif
