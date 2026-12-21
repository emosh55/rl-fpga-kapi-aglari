/* Otomatik uretildi: gen/gen_c.py (commit d4cd00c). Elle degistirmeyin.
 * Ag: CartPole-v1 G-2x128_k16_tau8_s0  giris 4x16 bit = 2 kelime, katmanlar [128, 128], eylem 2 */
#ifndef CARTPOLE_G_2X128_K16_TAU8_S0_POLICY_H
#define CARTPOLE_G_2X128_K16_TAU8_S0_POLICY_H
#include <stdint.h>
#define CP_POLICY_D 4
#define CP_POLICY_K 16
#define CP_POLICY_W 2
#define CP_POLICY_A 2
#define CP_POLICY_NET_ID "G-2x128_k16_tau8_s0"
extern const float cp_policy_thresholds[CP_POLICY_D * CP_POLICY_K];
void cp_policy_scores(const uint32_t in[CP_POLICY_W], int s[CP_POLICY_A]);
int cp_policy(const uint32_t in[CP_POLICY_W]);
int cp_policy_from_obs(const float x[CP_POLICY_D]);
#endif
