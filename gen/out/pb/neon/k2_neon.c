/* Otomatik uretildi: gen/gen_klasik_neon.py. PendubotT6-v0 K-32_b8_m_s0 (bit 8). */
#pragma GCC target("fpu=neon")
#include <arm_neon.h>
#include <stdint.h>
#ifndef __ARM_NEON
#error "NEON acilamadi: #pragma GCC target(\"fpu=neon\") bu derleyicide calismadi"
#endif
#include "k2_neon.h"
static const float k2_nmu[6] = {-0.9319981932640076f, 0.06728004664182663f, 0.8448764085769653f, 0.04978138580918312f, 0.30027973651885986f, -0.6146763563156128f};
static const float k2_nsd[6] = {0.5519995093345642f, 0.2775332033634186f, 0.5271073579788208f, 0.29993754625320435f, 3.5052802562713623f, 3.8360207080841064f};
static const int16_t k2_nW0[8][32] __attribute__((aligned(16))) = {{5, -7, -7, -46, 24, -9, 6, 2, -6, -10, -5, 4, -12, 5, 4, 2, 1, -22, 17, -16, 0, -13, 24, 5, -20, -2, -37, -23, -28, -5, -6, -25}, {-18, 0, 0, 11, -10, -15, 17, 9, 12, -12, -3, -7, -29, 3, -14, 0, 2, -11, 12, -12, -11, 9, 0, 10, -7, -9, 8, 3, 18, 13, 16, -24}, {17, 12, -4, 21, 7, 35, 30, 18, 0, -3, 11, 16, 25, 17, -4, 6, 1, 73, -9, 31, 45, 30, -10, 11, -19, -14, 10, 23, 9, 44, 0, -2}, {-8, 12, 6, 0, 11, -5, 5, -16, -10, -5, 14, 1, 1, -2, 14, 20, 18, 11, -3, -11, -2, -6, -4, 11, 5, 13, 13, -4, -7, -1, -17, 21}, {-2, -14, 29, -43, -12, 27, 21, -31, -13, 8, 35, 3, 42, -11, 47, 29, 15, 28, -34, 38, 25, -23, -48, -15, 0, -32, -18, -48, -24, 9, -57, 63}, {2, -23, -2, 6, -8, 22, 26, -12, -21, -2, -22, -17, 10, -29, 35, -23, -14, 13, 13, -7, -29, -16, 11, 14, 25, 18, -17, -14, -4, 24, -46, 44}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
static const int32_t k2_nB0[32] __attribute__((aligned(16))) = {-1798, 884, -69, 1317, -119, 372, -786, 845, -725, -887, -364, 1037, -180, -237, 709, 43, -444, 290, 94, 247, 3, 672, -91, 871, 154, 142, -507, 1344, 981, -1059, 393, 650};
static const int16_t k2_nW1[32][12] __attribute__((aligned(16))) = {{4, -8, 5, -11, 4, 10, -15, -11, -16, 0, 0, 0}, {4, 2, -29, 11, -46, -3, 0, -4, -10, 0, 0, 0}, {1, 5, 1, -4, -9, 5, 2, -13, 3, 0, 0, 0}, {-19, -18, -1, 4, 3, -5, 10, 8, 14, 0, 0, 0}, {5, 1, -9, -14, -3, 6, 0, 5, -15, 0, 0, 0}, {7, -10, -6, -8, 2, 13, -14, -7, -16, 0, 0, 0}, {11, -10, 4, -9, -11, 9, -16, -2, -4, 0, 0, 0}, {-25, 2, 3, 6, 3, -15, 5, 7, 3, 0, 0, 0}, {-7, -13, 0, -5, -1, -19, 4, 0, 7, 0, 0, 0}, {-3, 5, 2, -8, -2, -1, 4, -7, 3, 0, 0, 0}, {3, -1, -12, -11, -3, 12, -6, -2, -9, 0, 0, 0}, {-4, 0, -15, 4, -27, 4, -6, -3, -4, 0, 0, 0}, {13, 1, 7, -5, 9, 2, -16, -6, -19, 0, 0, 0}, {-11, -2, 7, -6, 17, 10, 3, 4, 5, 0, 0, 0}, {5, -23, 7, -24, 1, 8, -1, -4, 14, 0, 0, 0}, {-4, 2, -1, 18, -4, -15, -2, 3, -9, 0, 0, 0}, {6, -1, 1, -13, 8, 8, 1, 0, 5, 0, 0, 0}, {9, -7, -10, -9, -20, 12, -49, -37, -83, 0, 0, 0}, {-4, -16, -17, -3, 7, 5, -8, 8, 7, 0, 0, 0}, {-13, 13, 3, 16, -5, -9, 5, 3, -7, 0, 0, 0}, {-11, 5, -4, 8, 2, -16, 2, 11, 11, 0, 0, 0}, {-25, 22, -4, 5, -22, -7, 20, -3, 2, 0, 0, 0}, {-7, 7, 1, 13, -1, -14, 7, 1, 4, 0, 0, 0}, {1, 8, -33, -7, 15, 6, -15, -10, -8, 0, 0, 0}, {6, -2, -2, -16, 0, 5, -5, -24, 2, 0, 0, 0}, {3, -13, -13, -9, -13, 9, -12, -4, -4, 0, 0, 0}, {-9, -2, 63, 4, -82, -1, 13, 11, -31, 0, 0, 0}, {-16, 1, -5, 10, 2, -6, 1, 12, 5, 0, 0, 0}, {-14, -14, 5, 8, 3, -6, -9, 6, 8, 0, 0, 0}, {20, -64, -30, -6, -6, 10, 10, -16, -18, 0, 0, 0}, {-1, 6, 6, 5, 4, -61, 7, 8, 7, 0, 0, 0}, {10, -44, 4, -56, 17, 7, -20, -44, 4, 0, 0, 0}};
static const int32_t k2_nB1[12] __attribute__((aligned(16))) = {47, 877, 496, 186, -294, -40, -36, -646, 239, 0, 0, 0};
int k2_policy_neon(const float *x)
{
    float t[8] __attribute__((aligned(16)));
    for (int i = 0; i < 6; i++) t[i] = (x[i] - k2_nmu[i]) / k2_nsd[i];   /* skaler VFP, skaler kodla ayni */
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
    int16_t h1[32] __attribute__((aligned(16)));   /* katman 0: 6 -> 32 */
    for (int og = 0; og < 2; og++) {   /* 4 blok = 16 cikis ayni anda: bagimsiz biriktericiler */
            const int16_t *w = &k2_nW0[0][16 * og];
            int32x4_t a0 = vdupq_n_s32(0);
            int32x4_t a1 = vdupq_n_s32(0);
            int32x4_t a2 = vdupq_n_s32(0);
            int32x4_t a3 = vdupq_n_s32(0);
            const int16x4_t g0 = vld1_s16(h0 + 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 0), g0, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 4), g0, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 8), g0, 0);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 12), g0, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 32), g0, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 36), g0, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 40), g0, 1);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 44), g0, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 64), g0, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 68), g0, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 72), g0, 2);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 76), g0, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 96), g0, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 100), g0, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 104), g0, 3);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 108), g0, 3);
            const int16x4_t g1 = vld1_s16(h0 + 4);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 128), g1, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 132), g1, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 136), g1, 0);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 140), g1, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 160), g1, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 164), g1, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 168), g1, 1);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 172), g1, 1);
            a0 = vshlq_n_s32(a0, 1);
            a0 = vaddq_s32(a0, vld1q_s32(&k2_nB0[(16 * og + 0)]));
            a0 = vmaxq_s32(a0, vdupq_n_s32(0));
            a0 = vrshrq_n_s32(a0, 6);   /* (s + 2^5) >> 6, AP_RND */
            a0 = vminq_s32(a0, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 0), vmovn_s32(a0));
            a1 = vshlq_n_s32(a1, 1);
            a1 = vaddq_s32(a1, vld1q_s32(&k2_nB0[(16 * og + 4)]));
            a1 = vmaxq_s32(a1, vdupq_n_s32(0));
            a1 = vrshrq_n_s32(a1, 6);   /* (s + 2^5) >> 6, AP_RND */
            a1 = vminq_s32(a1, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 4), vmovn_s32(a1));
            a2 = vshlq_n_s32(a2, 1);
            a2 = vaddq_s32(a2, vld1q_s32(&k2_nB0[(16 * og + 8)]));
            a2 = vmaxq_s32(a2, vdupq_n_s32(0));
            a2 = vrshrq_n_s32(a2, 6);   /* (s + 2^5) >> 6, AP_RND */
            a2 = vminq_s32(a2, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 8), vmovn_s32(a2));
            a3 = vshlq_n_s32(a3, 1);
            a3 = vaddq_s32(a3, vld1q_s32(&k2_nB0[(16 * og + 12)]));
            a3 = vmaxq_s32(a3, vdupq_n_s32(0));
            a3 = vrshrq_n_s32(a3, 6);   /* (s + 2^5) >> 6, AP_RND */
            a3 = vminq_s32(a3, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 12), vmovn_s32(a3));
    }
    int32_t h2[12] __attribute__((aligned(16)));   /* katman 1: 32 -> 9 */
    {
            const int16_t *w = &k2_nW1[0][0];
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
            const int16x4_t g4 = vld1_s16(h1 + 16);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 192), g4, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 196), g4, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 200), g4, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 204), g4, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 208), g4, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 212), g4, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 216), g4, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 220), g4, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 224), g4, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 228), g4, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 232), g4, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 236), g4, 3);
            const int16x4_t g5 = vld1_s16(h1 + 20);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 240), g5, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 244), g5, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 248), g5, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 252), g5, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 256), g5, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 260), g5, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 264), g5, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 268), g5, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 272), g5, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 276), g5, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 280), g5, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 284), g5, 3);
            const int16x4_t g6 = vld1_s16(h1 + 24);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 288), g6, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 292), g6, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 296), g6, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 300), g6, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 304), g6, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 308), g6, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 312), g6, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 316), g6, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 320), g6, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 324), g6, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 328), g6, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 332), g6, 3);
            const int16x4_t g7 = vld1_s16(h1 + 28);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 336), g7, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 340), g7, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 344), g7, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 348), g7, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 352), g7, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 356), g7, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 360), g7, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 364), g7, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 368), g7, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 372), g7, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 376), g7, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 380), g7, 3);
            a0 = vshlq_n_s32(a0, 3);
            a0 = vaddq_s32(a0, vld1q_s32(&k2_nB1[(0 + 0)]));
            vst1q_s32(h2 + (0 + 0), a0);
            a1 = vshlq_n_s32(a1, 3);
            a1 = vaddq_s32(a1, vld1q_s32(&k2_nB1[(0 + 4)]));
            vst1q_s32(h2 + (0 + 4), a1);
            a2 = vshlq_n_s32(a2, 3);
            a2 = vaddq_s32(a2, vld1q_s32(&k2_nB1[(0 + 8)]));
            vst1q_s32(h2 + (0 + 8), a2);
    }
    int best = 0;
    for (int k = 1; k < 9; k++) if (h2[k] > h2[best]) best = k;   /* esitlikte en kucuk */
    return best;
}
