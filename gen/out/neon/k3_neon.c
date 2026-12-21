/* Otomatik uretildi: gen/gen_klasik_neon.py. CartPole-v1 K-16_b8_s0 (bit 8). */
#pragma GCC target("fpu=neon")
#include <arm_neon.h>
#include <stdint.h>
#ifndef __ARM_NEON
#error "NEON acilamadi: #pragma GCC target(\"fpu=neon\") bu derleyicide calismadi"
#endif
#include "k3_neon.h"
static const float k3_nmu[4] = {-0.25857454538345337f, -0.032049424946308136f, -2.8401798772392794e-05f, 0.00032376759918406606f};
static const float k3_nsd[4] = {0.09188234806060791f, 0.14990118145942688f, 0.011740743182599545f, 0.20238719880580902f};
static const int16_t k3_nW0[4][16] __attribute__((aligned(16))) = {{17, -15, 9, 9, -1, -34, 35, -1, -22, -21, -41, 17, 21, 16, 7, 5}, {-8, 52, 34, -17, -27, -30, 106, -28, -15, 27, 2, -61, -12, 44, -25, -32}, {23, -56, 3, -3, 24, 0, 16, -10, -1, -13, 26, -21, -4, -9, -31, 7}, {55, -24, 47, 47, -13, -65, 119, -57, 45, -71, 46, -72, -63, 66, 13, 65}};
static const int32_t k3_nB0[16] __attribute__((aligned(16))) = {-388, 374, 892, -210, 1482, 2038, 1554, 1434, 1470, 496, 1124, 1452, -1064, -164, 144, -1060};
static const int16_t k3_nW1[16][4] __attribute__((aligned(16))) = {{-14, 18, 0, 0}, {2, -10, 0, 0}, {-12, 4, 0, 0}, {-9, 1, 0, 0}, {13, -9, 0, 0}, {22, -28, 0, 0}, {-68, 67, 0, 0}, {21, -12, 0, 0}, {-6, 16, 0, 0}, {16, -9, 0, 0}, {-6, 7, 0, 0}, {17, -17, 0, 0}, {15, -20, 0, 0}, {-17, 23, 0, 0}, {-2, -10, 0, 0}, {-7, 10, 0, 0}};
static const int32_t k3_nB1[4] __attribute__((aligned(16))) = {-38, -303, 0, 0};
int k3_policy_neon(const float *x)
{
    float t[4] __attribute__((aligned(16)));
    for (int i = 0; i < 4; i++) t[i] = (x[i] - k3_nmu[i]) / k3_nsd[i];   /* skaler VFP, skaler kodla ayni */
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
    int16_t h1[16] __attribute__((aligned(16)));   /* katman 0: 4 -> 16 */
    for (int og = 0; og < 1; og++) {   /* 4 blok = 16 cikis ayni anda: bagimsiz biriktericiler */
            const int16_t *w = &k3_nW0[0][16 * og];
            int32x4_t a0 = vdupq_n_s32(0);
            int32x4_t a1 = vdupq_n_s32(0);
            int32x4_t a2 = vdupq_n_s32(0);
            int32x4_t a3 = vdupq_n_s32(0);
            const int16x4_t g0 = vld1_s16(h0 + 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 0), g0, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 4), g0, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 8), g0, 0);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 12), g0, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 16), g0, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 20), g0, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 24), g0, 1);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 28), g0, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 32), g0, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 36), g0, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 40), g0, 2);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 44), g0, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 48), g0, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 52), g0, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 56), g0, 3);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 60), g0, 3);
            a0 = vaddq_s32(a0, vld1q_s32(&k3_nB0[(16 * og + 0)]));
            a0 = vmaxq_s32(a0, vdupq_n_s32(0));
            a0 = vrshrq_n_s32(a0, 6);   /* (s + 2^5) >> 6, AP_RND */
            a0 = vminq_s32(a0, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 0), vmovn_s32(a0));
            a1 = vaddq_s32(a1, vld1q_s32(&k3_nB0[(16 * og + 4)]));
            a1 = vmaxq_s32(a1, vdupq_n_s32(0));
            a1 = vrshrq_n_s32(a1, 6);   /* (s + 2^5) >> 6, AP_RND */
            a1 = vminq_s32(a1, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 4), vmovn_s32(a1));
            a2 = vaddq_s32(a2, vld1q_s32(&k3_nB0[(16 * og + 8)]));
            a2 = vmaxq_s32(a2, vdupq_n_s32(0));
            a2 = vrshrq_n_s32(a2, 6);   /* (s + 2^5) >> 6, AP_RND */
            a2 = vminq_s32(a2, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 8), vmovn_s32(a2));
            a3 = vaddq_s32(a3, vld1q_s32(&k3_nB0[(16 * og + 12)]));
            a3 = vmaxq_s32(a3, vdupq_n_s32(0));
            a3 = vrshrq_n_s32(a3, 6);   /* (s + 2^5) >> 6, AP_RND */
            a3 = vminq_s32(a3, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 12), vmovn_s32(a3));
    }
    int32_t h2[4] __attribute__((aligned(16)));   /* katman 1: 16 -> 2 */
    {
            const int16_t *w = &k3_nW1[0][0];
            int32x4_t a0 = vdupq_n_s32(0);
            const int16x4_t g0 = vld1_s16(h1 + 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 0), g0, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 4), g0, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 8), g0, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 12), g0, 3);
            const int16x4_t g1 = vld1_s16(h1 + 4);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 16), g1, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 20), g1, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 24), g1, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 28), g1, 3);
            const int16x4_t g2 = vld1_s16(h1 + 8);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 32), g2, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 36), g2, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 40), g2, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 44), g2, 3);
            const int16x4_t g3 = vld1_s16(h1 + 12);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 48), g3, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 52), g3, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 56), g3, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 60), g3, 3);
            a0 = vaddq_s32(a0, vld1q_s32(&k3_nB1[(0 + 0)]));
            vst1q_s32(h2 + (0 + 0), a0);
    }
    int best = 0;
    for (int k = 1; k < 2; k++) if (h2[k] > h2[best]) best = k;   /* esitlikte en kucuk */
    return best;
}
