/* Otomatik uretildi: gen/gen_klasik_neon.py. CartPole-v1 K-lin_b4_s0 (bit 4). */
#pragma GCC target("fpu=neon")
#include <arm_neon.h>
#include <stdint.h>
#ifndef __ARM_NEON
#error "NEON acilamadi: #pragma GCC target(\"fpu=neon\") bu derleyicide calismadi"
#endif
#include "k0_neon.h"
static const float k0_nmu[4] = {-0.25857454538345337f, -0.032049424946308136f, -2.8401798772392794e-05f, 0.00032376759918406606f};
static const float k0_nsd[4] = {0.09188234806060791f, 0.14990118145942688f, 0.011740743182599545f, 0.20238719880580902f};
static const int16_t k0_nW0[4][4] __attribute__((aligned(16))) = {{-2, 0, 0, 0}, {-3, 4, 0, 0}, {-1, 1, 0, 0}, {-6, 7, 0, 0}};
static const int32_t k0_nB0[4] __attribute__((aligned(16))) = {1, 37, 0, 0};
int k0_policy_neon(const float *x)
{
    float t[4] __attribute__((aligned(16)));
    for (int i = 0; i < 4; i++) t[i] = (x[i] - k0_nmu[i]) / k0_nsd[i];   /* skaler VFP, skaler kodla ayni */
    const float32x4_t c32 = vdupq_n_f32(32.0f), c05 = vdupq_n_f32(0.5f);
    const float32x4_t lo = vdupq_n_f32(-128.0f), hi = vdupq_n_f32(127.0f);
    int16_t h0[4] __attribute__((aligned(16)));
    for (int v = 0; v < 1; v++) {
        float32x4_t u = vaddq_f32(vmulq_f32(vld1q_f32(t + 4 * v), c32), c05);
        u = vmaxq_f32(vminq_f32(u, hi), lo);
        int32x4_t q = vcvtq_s32_f32(u);                                        /* sifira dogru */
        q = vaddq_s32(q, vreinterpretq_s32_u32(vcgtq_f32(vcvtq_f32_s32(q), u)));   /* floor */
        vst1_s16(h0 + 4 * v, vmovn_s32(q));
    }
    int32_t h1[4] __attribute__((aligned(16)));   /* katman 0: 4 -> 2 */
    {
            const int16_t *w = &k0_nW0[0][0];
            int32x4_t a0 = vdupq_n_s32(0);
            const int16x4_t g0 = vld1_s16(h0 + 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 0), g0, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 4), g0, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 8), g0, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 12), g0, 3);
            a0 = vshlq_n_s32(a0, 4);
            a0 = vaddq_s32(a0, vld1q_s32(&k0_nB0[(0 + 0)]));
            vst1q_s32(h1 + (0 + 0), a0);
    }
    int best = 0;
    for (int k = 1; k < 2; k++) if (h1[k] > h1[best]) best = k;   /* esitlikte en kucuk */
    return best;
}
