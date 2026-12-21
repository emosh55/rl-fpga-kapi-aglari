/* Otomatik uretildi: gen/gen_klasik_neon.py. CartPole-v1 K-16x16_b8_s0 (bit 8). */
#pragma GCC target("fpu=neon")
#include <arm_neon.h>
#include <stdint.h>
#ifndef __ARM_NEON
#error "NEON acilamadi: #pragma GCC target(\"fpu=neon\") bu derleyicide calismadi"
#endif
#include "k4_neon.h"
static const float k4_nmu[4] = {-0.25857454538345337f, -0.032049424946308136f, -2.8401798772392794e-05f, 0.00032376759918406606f};
static const float k4_nsd[4] = {0.09188234806060791f, 0.14990118145942688f, 0.011740743182599545f, 0.20238719880580902f};
static const int16_t k4_nW0[4][16] __attribute__((aligned(16))) = {{-6, -32, 13, 19, -4, -21, 11, 3, -16, -37, -19, 22, 17, 23, 3, 26}, {9, 25, 41, 22, -33, 10, 32, -28, -43, 26, -2, 9, 12, 55, -62, 7}, {2, 0, 2, -13, 14, -2, 24, -14, 4, -31, 35, 6, -20, 5, -9, 29}, {54, -9, 59, 60, -45, -16, -5, -19, 37, -58, 44, 22, -26, 58, -73, 63}};
static const int32_t k4_nB0[16] __attribute__((aligned(16))) = {-972, -464, 1172, -402, 1210, 804, -890, 1112, 774, 426, 902, -506, -718, 884, 936, -480};
static const int16_t k4_nW1[16][16] __attribute__((aligned(16))) = {{-2, 33, 21, 4, -13, -9, 37, 27, 46, -3, -5, 3, -34, 39, -13, 31}, {-11, 6, -3, 9, 17, -7, 2, 1, 1, 22, 7, 15, -20, 3, 8, -15}, {-5, 4, 19, -7, -17, -11, 19, -46, 17, -23, -11, -15, -15, 26, -8, 24}, {-8, 3, 19, -11, -8, -15, 1, 37, 3, 30, 9, -6, -6, 24, 4, 25}, {-6, 8, 2, 17, 3, 18, -3, 44, -4, 33, 20, 19, 17, 0, 8, -15}, {-5, 2, 3, 23, 22, 8, 7, 9, -2, 15, 3, 25, 7, 23, 20, -69}, {-7, 21, 14, 1, 8, -3, -68, -2, 28, 0, -13, -1, -7, 5, 1, -9}, {12, 17, 13, 13, 7, 29, 20, -2, 19, -14, -1, 26, 19, 23, 20, 6}, {3, 21, 11, 10, 17, 14, 2, -38, 18, -112, 8, 21, 16, 19, 4, 15}, {9, -6, -4, 17, 14, 24, 4, 2, -9, 0, 10, 17, 6, -15, 1, -6}, {-3, 15, 15, 4, -10, -8, 7, 27, 26, -7, -12, -6, 4, 25, -5, -6}, {9, -2, 2, -6, 11, -18, -4, 5, -4, 14, 3, 4, -16, -5, -13, 5}, {-2, 0, 18, 19, -12, -1, -20, 26, -2, 23, -9, 19, 5, -7, 15, -6}, {-4, 56, 38, -26, -18, -9, 13, -29, 44, -24, -6, -27, -14, 39, -18, 38}, {-17, -43, -25, 35, 27, 33, -30, 26, -30, 24, 22, 19, 42, -16, 12, -20}, {3, 19, 7, -2, -10, -24, 5, -8, 17, -31, 4, -11, -23, 26, -17, 34}};
static const int32_t k4_nB1[16] __attribute__((aligned(16))) = {-1116, 1308, 308, -12, 1384, 808, 1540, -1312, 1324, -820, 516, -272, 724, 272, 1188, 480};
static const int16_t k4_nW2[16][4] __attribute__((aligned(16))) = {{-2, -2, 0, 0}, {-27, 30, 0, 0}, {-21, 9, 0, 0}, {18, -16, 0, 0}, {22, -14, 0, 0}, {42, -32, 0, 0}, {-19, 6, 0, 0}, {53, -73, 0, 0}, {-5, 28, 0, 0}, {42, -51, 0, 0}, {7, -6, 0, 0}, {22, -21, 0, 0}, {6, -20, 0, 0}, {-16, 15, 0, 0}, {5, -14, 0, 0}, {-38, 17, 0, 0}};
static const int32_t k4_nB2[4] __attribute__((aligned(16))) = {-318, -64, 0, 0};
int k4_policy_neon(const float *x)
{
    float t[4] __attribute__((aligned(16)));
    for (int i = 0; i < 4; i++) t[i] = (x[i] - k4_nmu[i]) / k4_nsd[i];   /* skaler VFP, skaler kodla ayni */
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
            const int16_t *w = &k4_nW0[0][16 * og];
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
            a0 = vaddq_s32(a0, vld1q_s32(&k4_nB0[(16 * og + 0)]));
            a0 = vmaxq_s32(a0, vdupq_n_s32(0));
            a0 = vrshrq_n_s32(a0, 5);   /* (s + 2^4) >> 5, AP_RND */
            a0 = vminq_s32(a0, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 0), vmovn_s32(a0));
            a1 = vaddq_s32(a1, vld1q_s32(&k4_nB0[(16 * og + 4)]));
            a1 = vmaxq_s32(a1, vdupq_n_s32(0));
            a1 = vrshrq_n_s32(a1, 5);   /* (s + 2^4) >> 5, AP_RND */
            a1 = vminq_s32(a1, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 4), vmovn_s32(a1));
            a2 = vaddq_s32(a2, vld1q_s32(&k4_nB0[(16 * og + 8)]));
            a2 = vmaxq_s32(a2, vdupq_n_s32(0));
            a2 = vrshrq_n_s32(a2, 5);   /* (s + 2^4) >> 5, AP_RND */
            a2 = vminq_s32(a2, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 8), vmovn_s32(a2));
            a3 = vaddq_s32(a3, vld1q_s32(&k4_nB0[(16 * og + 12)]));
            a3 = vmaxq_s32(a3, vdupq_n_s32(0));
            a3 = vrshrq_n_s32(a3, 5);   /* (s + 2^4) >> 5, AP_RND */
            a3 = vminq_s32(a3, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 12), vmovn_s32(a3));
    }
    int16_t h2[16] __attribute__((aligned(16)));   /* katman 1: 16 -> 16 */
    for (int og = 0; og < 1; og++) {   /* 4 blok = 16 cikis ayni anda: bagimsiz biriktericiler */
            const int16_t *w = &k4_nW1[0][16 * og];
            int32x4_t a0 = vdupq_n_s32(0);
            int32x4_t a1 = vdupq_n_s32(0);
            int32x4_t a2 = vdupq_n_s32(0);
            int32x4_t a3 = vdupq_n_s32(0);
            const int16x4_t g0 = vld1_s16(h1 + 0);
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
            const int16x4_t g1 = vld1_s16(h1 + 4);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 64), g1, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 68), g1, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 72), g1, 0);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 76), g1, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 80), g1, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 84), g1, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 88), g1, 1);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 92), g1, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 96), g1, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 100), g1, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 104), g1, 2);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 108), g1, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 112), g1, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 116), g1, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 120), g1, 3);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 124), g1, 3);
            const int16x4_t g2 = vld1_s16(h1 + 8);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 128), g2, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 132), g2, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 136), g2, 0);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 140), g2, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 144), g2, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 148), g2, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 152), g2, 1);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 156), g2, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 160), g2, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 164), g2, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 168), g2, 2);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 172), g2, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 176), g2, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 180), g2, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 184), g2, 3);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 188), g2, 3);
            const int16x4_t g3 = vld1_s16(h1 + 12);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 192), g3, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 196), g3, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 200), g3, 0);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 204), g3, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 208), g3, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 212), g3, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 216), g3, 1);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 220), g3, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 224), g3, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 228), g3, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 232), g3, 2);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 236), g3, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 240), g3, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 244), g3, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 248), g3, 3);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 252), g3, 3);
            a0 = vaddq_s32(a0, vld1q_s32(&k4_nB1[(16 * og + 0)]));
            a0 = vmaxq_s32(a0, vdupq_n_s32(0));
            a0 = vrshrq_n_s32(a0, 7);   /* (s + 2^6) >> 7, AP_RND */
            a0 = vminq_s32(a0, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h2 + (16 * og + 0), vmovn_s32(a0));
            a1 = vaddq_s32(a1, vld1q_s32(&k4_nB1[(16 * og + 4)]));
            a1 = vmaxq_s32(a1, vdupq_n_s32(0));
            a1 = vrshrq_n_s32(a1, 7);   /* (s + 2^6) >> 7, AP_RND */
            a1 = vminq_s32(a1, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h2 + (16 * og + 4), vmovn_s32(a1));
            a2 = vaddq_s32(a2, vld1q_s32(&k4_nB1[(16 * og + 8)]));
            a2 = vmaxq_s32(a2, vdupq_n_s32(0));
            a2 = vrshrq_n_s32(a2, 7);   /* (s + 2^6) >> 7, AP_RND */
            a2 = vminq_s32(a2, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h2 + (16 * og + 8), vmovn_s32(a2));
            a3 = vaddq_s32(a3, vld1q_s32(&k4_nB1[(16 * og + 12)]));
            a3 = vmaxq_s32(a3, vdupq_n_s32(0));
            a3 = vrshrq_n_s32(a3, 7);   /* (s + 2^6) >> 7, AP_RND */
            a3 = vminq_s32(a3, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h2 + (16 * og + 12), vmovn_s32(a3));
    }
    int32_t h3[4] __attribute__((aligned(16)));   /* katman 2: 16 -> 2 */
    {
            const int16_t *w = &k4_nW2[0][0];
            int32x4_t a0 = vdupq_n_s32(0);
            const int16x4_t g0 = vld1_s16(h2 + 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 0), g0, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 4), g0, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 8), g0, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 12), g0, 3);
            const int16x4_t g1 = vld1_s16(h2 + 4);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 16), g1, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 20), g1, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 24), g1, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 28), g1, 3);
            const int16x4_t g2 = vld1_s16(h2 + 8);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 32), g2, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 36), g2, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 40), g2, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 44), g2, 3);
            const int16x4_t g3 = vld1_s16(h2 + 12);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 48), g3, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 52), g3, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 56), g3, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 60), g3, 3);
            a0 = vaddq_s32(a0, vld1q_s32(&k4_nB2[(0 + 0)]));
            vst1q_s32(h3 + (0 + 0), a0);
    }
    int best = 0;
    for (int k = 1; k < 2; k++) if (h3[k] > h3[best]) best = k;   /* esitlikte en kucuk */
    return best;
}
