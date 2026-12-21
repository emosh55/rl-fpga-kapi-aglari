/* Otomatik uretildi: gen/gen_klasik_neon.py. PendubotT6-v0 K-lin_b8_m_s0 (bit 8). */
#pragma GCC target("fpu=neon")
#include <arm_neon.h>
#include <stdint.h>
#ifndef __ARM_NEON
#error "NEON acilamadi: #pragma GCC target(\"fpu=neon\") bu derleyicide calismadi"
#endif
#include "k0_neon.h"
static const float k0_nmu[6] = {-0.9319981932640076f, 0.06728004664182663f, 0.8448764085769653f, 0.04978138580918312f, 0.30027973651885986f, -0.6146763563156128f};
static const float k0_nsd[6] = {0.5519995093345642f, 0.2775332033634186f, 0.5271073579788208f, 0.29993754625320435f, 3.5052802562713623f, 3.8360207080841064f};
static const int16_t k0_nW0[8][12] __attribute__((aligned(16))) = {{29, -24, 5, -82, -7, 47, -27, 62, -7, 0, 0, 0}, {-51, -18, -12, 23, -15, -24, 18, 13, 33, 0, 0, 0}, {-23, 20, 7, 52, 22, -11, -11, 26, -40, 0, 0, 0}, {47, -15, -23, -25, -24, 47, -33, 13, -29, 0, 0, 0}, {68, 4, 18, -20, 34, 53, -34, -54, -66, 0, 0, 0}, {72, -54, 1, -95, 39, 77, -57, -41, -5, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
static const int32_t k0_nB0[12] __attribute__((aligned(16))) = {-1861, -2252, -3963, 1842, -4725, 2250, -5492, -1667, -3730, 0, 0, 0};
int k0_policy_neon(const float *x)
{
    float t[8] __attribute__((aligned(16)));
    for (int i = 0; i < 6; i++) t[i] = (x[i] - k0_nmu[i]) / k0_nsd[i];   /* skaler VFP, skaler kodla ayni */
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
    int32_t h1[12] __attribute__((aligned(16)));   /* katman 0: 6 -> 9 */
    {
            const int16_t *w = &k0_nW0[0][0];
            int32x4_t a0 = vdupq_n_s32(0);
            int32x4_t a1 = vdupq_n_s32(0);
            int32x4_t a2 = vdupq_n_s32(0);
            const int16x4_t g0 = vld1_s16(h0 + 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 0), g0, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 4), g0, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 8), g0, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 12), g0, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 16), g0, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 20), g0, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 24), g0, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 28), g0, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 32), g0, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 36), g0, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 40), g0, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 44), g0, 3);
            const int16x4_t g1 = vld1_s16(h0 + 4);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 48), g1, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 52), g1, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 56), g1, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 60), g1, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 64), g1, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 68), g1, 1);
            a0 = vshlq_n_s32(a0, 1);
            a0 = vaddq_s32(a0, vld1q_s32(&k0_nB0[(0 + 0)]));
            vst1q_s32(h1 + (0 + 0), a0);
            a1 = vshlq_n_s32(a1, 1);
            a1 = vaddq_s32(a1, vld1q_s32(&k0_nB0[(0 + 4)]));
            vst1q_s32(h1 + (0 + 4), a1);
            a2 = vshlq_n_s32(a2, 1);
            a2 = vaddq_s32(a2, vld1q_s32(&k0_nB0[(0 + 8)]));
            vst1q_s32(h1 + (0 + 8), a2);
    }
    int best = 0;
    for (int k = 1; k < 9; k++) if (h1[k] > h1[best]) best = k;   /* esitlikte en kucuk */
    return best;
}
