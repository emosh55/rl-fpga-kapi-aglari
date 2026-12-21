/* Otomatik uretildi: gen/gen_klasik_neon.py. CartPole-v1 K-lin_b0_s0 (float32). */
#pragma GCC target("fpu=neon")
#include <arm_neon.h>
#include <stdint.h>
#ifndef __ARM_NEON
#error "NEON acilamadi: #pragma GCC target(\"fpu=neon\") bu derleyicide calismadi"
#endif
#include "k2_neon.h"
static const float k2_nmu[4] = {-0.25857454538345337f, -0.032049424946308136f, -2.8401798772392794e-05f, 0.00032376759918406606f};
static const float k2_nsd[4] = {0.09188234806060791f, 0.14990118145942688f, 0.011740743182599545f, 0.20238719880580902f};
static const float k2_nW0[4][4] __attribute__((aligned(16))) = {{-1.0627769231796265f, 0.17180252075195312f, 0.0f, 0.0f}, {-1.743196964263916f, 2.2346765995025635f, 0.0f, 0.0f}, {-0.2895963490009308f, 0.6001424789428711f, 0.0f, 0.0f}, {-3.3252429962158203f, 3.6828582286834717f, 0.0f, 0.0f}};
static const float k2_nB0[4] __attribute__((aligned(16))) = {-0.00042852782644331455f, 0.037543587386608124f, 0.0f, 0.0f};
int k2_policy_neon(const float *x)
{
    float h0[4] __attribute__((aligned(16)));
    for (int i = 0; i < 4; i++) h0[i] = (x[i] - k2_nmu[i]) / k2_nsd[i];   /* skaler VFP */
    float h1[4] __attribute__((aligned(16)));   /* katman 0: 4 -> 2 */
    {
            const float *w = &k2_nW0[0][0];
            float32x4_t a0 = vdupq_n_f32(0.0f);
            const float32x2_t g0 = vld1_f32(h0 + 0);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 0), g0, 0);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 4), g0, 1);
            const float32x2_t g1 = vld1_f32(h0 + 2);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 8), g1, 0);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 12), g1, 1);
            a0 = vaddq_f32(a0, vld1q_f32(&k2_nB0[(0 + 0)]));
            vst1q_f32(h1 + (0 + 0), a0);
    }
    int best = 0;
    for (int k = 1; k < 2; k++) if (h1[k] > h1[best]) best = k;   /* esitlikte en kucuk */
    return best;
}
