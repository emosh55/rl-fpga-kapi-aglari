/* Otomatik uretildi: gen/gen_klasik_neon.py. LunarLander-v3 K-lin_b4_s0 (bit 4). */
#pragma GCC target("fpu=neon")
#include <arm_neon.h>
#include <stdint.h>
#ifndef __ARM_NEON
#error "NEON acilamadi: #pragma GCC target(\"fpu=neon\") bu derleyicide calismadi"
#endif
#include "k10_neon.h"
static const float k10_nmu[8] = {-0.008506808429956436f, 0.48068612813949585f, 0.006351339630782604f, -0.19086144864559174f, -0.0019885487854480743f, -0.00017070205649361014f, 0.22779999673366547f, 0.2662000060081482f};
static const float k10_nsd[8] = {0.16725733876228333f, 0.47248613834381104f, 0.18974705040454865f, 0.14059080183506012f, 0.09719007462263107f, 0.08368290215730667f, 0.41935402154922485f, 0.44201698899269104f};
static const int16_t k10_nW0[8][4] __attribute__((aligned(16))) = {{0, 2, 0, -1}, {2, 0, -3, 0}, {0, 3, 0, -2}, {3, 0, -7, 2}, {0, -3, 0, 3}, {0, -2, 1, 2}, {2, 1, -3, -1}, {-1, 0, 3, 0}};
static const int32_t k10_nB0[4] __attribute__((aligned(16))) = {984, 115, -988, 279};
int k10_policy_neon(const float *x)
{
    float t[8] __attribute__((aligned(16)));
    for (int i = 0; i < 8; i++) t[i] = (x[i] - k10_nmu[i]) / k10_nsd[i];   /* skaler VFP, skaler kodla ayni */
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
    int32_t h1[4] __attribute__((aligned(16)));   /* katman 0: 8 -> 4 */
    {
            const int16_t *w = &k10_nW0[0][0];
            int32x4_t a0 = vdupq_n_s32(0);
            const int16x4_t g0 = vld1_s16(h0 + 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 0), g0, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 4), g0, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 8), g0, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 12), g0, 3);
            const int16x4_t g1 = vld1_s16(h0 + 4);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 16), g1, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 20), g1, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 24), g1, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 28), g1, 3);
            a0 = vshlq_n_s32(a0, 4);
            a0 = vaddq_s32(a0, vld1q_s32(&k10_nB0[(0 + 0)]));
            vst1q_s32(h1 + (0 + 0), a0);
    }
    int best = 0;
    for (int k = 1; k < 4; k++) if (h1[k] > h1[best]) best = k;   /* esitlikte en kucuk */
    return best;
}
