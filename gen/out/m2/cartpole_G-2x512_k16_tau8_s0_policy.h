/* Otomatik uretildi: gen/gen_c.py (commit 8c89c92). Elle degistirmeyin.
 * Ag: CartPole-v1 G-2x512_k16_tau8_s0  giris 4x16 bit = 2 kelime, katmanlar [512, 512], eylem 2 */
#ifndef CARTPOLE_G_2X512_K16_TAU8_S0_POLICY_H
#define CARTPOLE_G_2X512_K16_TAU8_S0_POLICY_H
#include <stdint.h>
#define R3_POLICY_D 4
#define R3_POLICY_K 16
#define R3_POLICY_W 2
#define R3_POLICY_A 2
#define R3_POLICY_NET_ID "G-2x512_k16_tau8_s0"
extern const float r3_policy_thresholds[R3_POLICY_D * R3_POLICY_K];
void r3_policy_scores(const uint32_t in[R3_POLICY_W], int s[R3_POLICY_A]);
int r3_policy(const uint32_t in[R3_POLICY_W]);
int r3_policy_from_obs(const float x[R3_POLICY_D]);
#endif
