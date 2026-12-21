/* Otomatik uretildi: gen/gen_klasik_neon.py. Acrobot-v1 K-lin_b4_s0 (bit 4). */
#pragma GCC target("fpu=neon")
#include <arm_neon.h>
#include <stdint.h>
#ifndef __ARM_NEON
#error "NEON acilamadi: #pragma GCC target(\"fpu=neon\") bu derleyicide calismadi"
#endif
#include "k5_neon.h"
static const float k5_nmu[6] = {0.5977615118026733f, 0.002149690641090274f, 0.20145685970783234f, -0.0054397559724748135f, 0.039861708879470825f, 0.10037637501955032f};
static const float k5_nsd[6] = {0.44338303804397583f, 0.6678998470306396f, 0.7047998905181885f, 0.6801698803901672f, 2.3165502548217773f, 3.4605467319488525f};
static const int16_t k5_nW0[8][4] __attribute__((aligned(16))) = {{0, 0, 0, 0}, {-3, 0, 3, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {1, -2, -1, 0}, {-5, -1, 5, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
static const int32_t k5_nB0[4] __attribute__((aligned(16))) = {1529, -2729, 2094, 0};
int k5_policy_neon(const float *x)
{
    float t[8] __attribute__((aligned(16)));
    for (int i = 0; i < 6; i++) t[i] = (x[i] - k5_nmu[i]) / k5_nsd[i];   /* skaler VFP, skaler kodla ayni */
    t[6] = 0.0f;
    t[7] = 0.0f;
    const float32x4_t c32 = vdupq_n_f32(32.0f), c05 = vdupq_n_f32(0.5f);
    const float32x4_t lo = vdupq_n_f32(-128.0f), hi = vdupq_n_f32(127.0f);
    int16_t h0[8] __attribute__((aligned(16)));
    for (int v = 0; v < 2; v++) {
        float32x4_t u = vaddq_f32(vmulq_f32(vld1q_f32(t + 4 * v), c32), c05);
        u = vmaxq_f32(vminq_f32(u, hi), lo);
        int32x4_t q = vcvtq_s32_f32(u);                                        /* sifira dogru */
        q = vaddq_s32(q, vreinterpretq_s32_u32(vcgtq_f32(vcvtq_f32_s32(q), u)));   /* floor */
        vst1_s16(h0 + 4 * v, vmovn_s32(q));
    }
    int32_t h1[4] __attribute__((aligned(16)));   /* katman 0: 6 -> 3 */
    {
            const int16_t *w = &k5_nW0[0][0];
            int32x4_t a0 = vdupq_n_s32(0);
            const int16x4_t g0 = vld1_s16(h0 + 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 0), g0, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 4), g0, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 8), g0, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 12), g0, 3);
            const int16x4_t g1 = vld1_s16(h0 + 4);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 16), g1, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 20), g1, 1);
            a0 = vshlq_n_s32(a0, 5);
            a0 = vaddq_s32(a0, vld1q_s32(&k5_nB0[(0 + 0)]));
            vst1q_s32(h1 + (0 + 0), a0);
    }
    int best = 0;
    for (int k = 1; k < 3; k++) if (h1[k] > h1[best]) best = k;   /* esitlikte en kucuk */
    return best;
}
