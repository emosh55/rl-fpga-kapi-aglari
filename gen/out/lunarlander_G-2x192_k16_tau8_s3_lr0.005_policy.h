/* Otomatik uretildi: gen/gen_c.py (commit 8ba4fe5). Elle degistirmeyin.
 * Ag: LunarLander-v3 G-2x192_k16_tau8_s3_lr0.005  giris 8x16 bit = 4 kelime, katmanlar [192, 192], eylem 4 */
#ifndef LUNARLANDER_G_2X192_K16_TAU8_S3_LR0_005_POLICY_H
#define LUNARLANDER_G_2X192_K16_TAU8_S3_LR0_005_POLICY_H
#include <stdint.h>
#define POLICY_D 8
#define POLICY_K 16
#define POLICY_W 4
#define POLICY_A 4
#define POLICY_NET_ID "G-2x192_k16_tau8_s3_lr0.005"
extern const float policy_thresholds[POLICY_D * POLICY_K];
void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A]);
int policy(const uint32_t in[POLICY_W]);
int policy_from_obs(const float x[POLICY_D]);
#endif
