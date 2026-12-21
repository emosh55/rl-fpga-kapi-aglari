/* Otomatik uretildi: gen/gen_klasik_neon.py. PendubotT6-v0 K-16_b8_m_s0 (bit 8). */
#pragma GCC target("fpu=neon")
#include <arm_neon.h>
#include <stdint.h>
#ifndef __ARM_NEON
#error "NEON acilamadi: #pragma GCC target(\"fpu=neon\") bu derleyicide calismadi"
#endif
#include "k1_neon.h"
static const float k1_nmu[6] = {-0.9319981932640076f, 0.06728004664182663f, 0.8448764085769653f, 0.04978138580918312f, 0.30027973651885986f, -0.6146763563156128f};
static const float k1_nsd[6] = {0.5519995093345642f, 0.2775332033634186f, 0.5271073579788208f, 0.29993754625320435f, 3.5052802562713623f, 3.8360207080841064f};
static const int16_t k1_nW0[8][16] __attribute__((aligned(16))) = {{13, 11, -13, 7, 17, 10, -8, -32, 17, -14, -2, 24, -26, -21, -9, 2}, {-18, -7, -3, 18, -19, 17, 13, -14, 32, -7, -16, -18, -2, -9, -25, 14}, {14, 21, 14, 12, 26, 28, 9, 18, 19, 21, -25, 28, 1, 29, -10, -6}, {-1, -5, -9, 5, 22, -15, -16, -26, -12, -15, 22, 21, 20, -3, 24, -14}, {26, -8, 16, -31, 8, -10, -21, 16, 6, 15, 31, 5, 3, 24, 77, -43}, {-22, -40, -49, -7, -34, -14, -10, 0, 35, -68, 27, -27, -8, 9, 58, -34}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
static const int32_t k1_nB0[16] __attribute__((aligned(16))) = {151, 16, 36, 2236, -11, 872, 2142, -2855, -162, 927, 889, -363, 2554, 1437, 521, 443};
static const int16_t k1_nW1[16][12] __attribute__((aligned(16))) = {{8, 1, 9, -8, 7, 9, -9, -13, -13, 0, 0, 0}, {-2, -9, -1, -4, 7, 5, 1, 11, 9, 0, 0, 0}, {4, 0, -11, -16, 5, 17, 5, 0, 4, 0, 0, 0}, {-21, -7, -14, 4, 4, -6, -2, 6, 0, 0, 0, 0}, {-4, 5, -26, 16, -15, -18, 4, 4, -10, 0, 0, 0}, {1, 0, 3, 10, 1, -1, -5, 0, -10, 0, 0, 0}, {-18, -8, -1, -2, -4, -10, 2, 2, 11, 0, 0, 0}, {12, 1, 5, -9, 7, 3, -9, -11, -18, 0, 0, 0}, {4, -4, 3, -11, -2, 6, 0, -5, 1, 0, 0, 0}, {-14, 4, 4, 17, -13, -21, 1, 1, -3, 0, 0, 0}, {3, -4, -4, -15, -8, 8, -4, -8, 6, 0, 0, 0}, {3, 3, 15, -15, 3, 13, 0, 4, 2, 0, 0, 0}, {6, -10, -6, 1, -23, 3, -11, -10, -23, 0, 0, 0}, {1, 4, -5, 0, 1, 7, -34, -27, -16, 0, 0, 0}, {12, -21, 12, -65, 16, 8, 2, -21, 10, 0, 0, 0}, {1, 7, -4, 0, 4, -31, 7, 5, 9, 0, 0, 0}};
static const int32_t k1_nB1[12] __attribute__((aligned(16))) = {-762, -324, -2082, 520, -1070, 144, -536, 1124, -516, 0, 0, 0};
int k1_policy_neon(const float *x)
{
    float t[8] __attribute__((aligned(16)));
    for (int i = 0; i < 6; i++) t[i] = (x[i] - k1_nmu[i]) / k1_nsd[i];   /* skaler VFP, skaler kodla ayni */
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
    int16_t h1[16] __attribute__((aligned(16)));   /* katman 0: 6 -> 16 */
    for (int og = 0; og < 1; og++) {   /* 4 blok = 16 cikis ayni anda: bagimsiz biriktericiler */
            const int16_t *w = &k1_nW0[0][16 * og];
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
            const int16x4_t g1 = vld1_s16(h0 + 4);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 64), g1, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 68), g1, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 72), g1, 0);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 76), g1, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 80), g1, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 84), g1, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 88), g1, 1);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 92), g1, 1);
            a0 = vshlq_n_s32(a0, 1);
            a0 = vaddq_s32(a0, vld1q_s32(&k1_nB0[(16 * og + 0)]));
            a0 = vmaxq_s32(a0, vdupq_n_s32(0));
            a0 = vrshrq_n_s32(a0, 7);   /* (s + 2^6) >> 7, AP_RND */
            a0 = vminq_s32(a0, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 0), vmovn_s32(a0));
            a1 = vshlq_n_s32(a1, 1);
            a1 = vaddq_s32(a1, vld1q_s32(&k1_nB0[(16 * og + 4)]));
            a1 = vmaxq_s32(a1, vdupq_n_s32(0));
            a1 = vrshrq_n_s32(a1, 7);   /* (s + 2^6) >> 7, AP_RND */
            a1 = vminq_s32(a1, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 4), vmovn_s32(a1));
            a2 = vshlq_n_s32(a2, 1);
            a2 = vaddq_s32(a2, vld1q_s32(&k1_nB0[(16 * og + 8)]));
            a2 = vmaxq_s32(a2, vdupq_n_s32(0));
            a2 = vrshrq_n_s32(a2, 7);   /* (s + 2^6) >> 7, AP_RND */
            a2 = vminq_s32(a2, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 8), vmovn_s32(a2));
            a3 = vshlq_n_s32(a3, 1);
            a3 = vaddq_s32(a3, vld1q_s32(&k1_nB0[(16 * og + 12)]));
            a3 = vmaxq_s32(a3, vdupq_n_s32(0));
            a3 = vrshrq_n_s32(a3, 7);   /* (s + 2^6) >> 7, AP_RND */
            a3 = vminq_s32(a3, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 12), vmovn_s32(a3));
    }
    int32_t h2[12] __attribute__((aligned(16)));   /* katman 1: 16 -> 9 */
    {
            const int16_t *w = &k1_nW1[0][0];
            int32x4_t a0 = vdupq_n_s32(0);
            int32x4_t a1 = vdupq_n_s32(0);
            int32x4_t a2 = vdupq_n_s32(0);
            const int16x4_t g0 = vld1_s16(h1 + 0);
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
            const int16x4_t g1 = vld1_s16(h1 + 4);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 48), g1, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 52), g1, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 56), g1, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 60), g1, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 64), g1, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 68), g1, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 72), g1, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 76), g1, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 80), g1, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 84), g1, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 88), g1, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 92), g1, 3);
            const int16x4_t g2 = vld1_s16(h1 + 8);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 96), g2, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 100), g2, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 104), g2, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 108), g2, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 112), g2, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 116), g2, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 120), g2, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 124), g2, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 128), g2, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 132), g2, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 136), g2, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 140), g2, 3);
            const int16x4_t g3 = vld1_s16(h1 + 12);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 144), g3, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 148), g3, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 152), g3, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 156), g3, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 160), g3, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 164), g3, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 168), g3, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 172), g3, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 176), g3, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 180), g3, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 184), g3, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 188), g3, 3);
            a0 = vshlq_n_s32(a0, 4);
            a0 = vaddq_s32(a0, vld1q_s32(&k1_nB1[(0 + 0)]));
            vst1q_s32(h2 + (0 + 0), a0);
            a1 = vshlq_n_s32(a1, 4);
            a1 = vaddq_s32(a1, vld1q_s32(&k1_nB1[(0 + 4)]));
            vst1q_s32(h2 + (0 + 4), a1);
            a2 = vshlq_n_s32(a2, 4);
            a2 = vaddq_s32(a2, vld1q_s32(&k1_nB1[(0 + 8)]));
            vst1q_s32(h2 + (0 + 8), a2);
    }
    int best = 0;
    for (int k = 1; k < 9; k++) if (h2[k] > h2[best]) best = k;   /* esitlikte en kucuk */
    return best;
}
