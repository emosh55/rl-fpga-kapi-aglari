/* Otomatik uretildi: gen/gen_klasik_neon.py. PendubotT6-v0 K-64_b8_m_s0 (bit 8). */
#pragma GCC target("fpu=neon")
#include <arm_neon.h>
#include <stdint.h>
#ifndef __ARM_NEON
#error "NEON acilamadi: #pragma GCC target(\"fpu=neon\") bu derleyicide calismadi"
#endif
#include "k2_neon.h"
static const float k2_nmu[6] = {-0.9319981932640076f, 0.06728004664182663f, 0.8448764085769653f, 0.04978138580918312f, 0.30027973651885986f, -0.6146763563156128f};
static const float k2_nsd[6] = {0.5519995093345642f, 0.2775332033634186f, 0.5271073579788208f, 0.29993754625320435f, 3.5052802562713623f, 3.8360207080841064f};
static const int16_t k2_nW0[8][64] __attribute__((aligned(16))) = {{-45, 35, -33, 55, 5, 13, -27, 1, 15, -13, -2, 27, 1, -22, 9, -3, -17, -3, 7, -12, -13, 23, 42, -24, -10, -31, 8, -27, -60, -27, 13, 4, -37, -13, -10, 20, 0, 31, -24, -6, 9, -14, -26, 31, -20, -1, 2, -19, -42, 30, 38, -6, -40, 1, 32, 5, 18, -3, 7, -31, 19, 5, 29, -55}, {-26, -24, -21, 32, 1, -20, 10, -4, -16, 23, -27, -25, -44, -14, -25, -5, -7, 11, 14, -22, -18, 11, -23, -7, -13, -12, 5, 1, 9, 8, 7, -19, -12, -5, 10, 16, 28, 7, 27, 19, -10, 35, 1, -25, 14, 15, -29, 33, 7, -1, 15, 18, 12, -36, 12, 19, -12, -18, 17, -38, -15, 7, -4, 21}, {-5, 27, -2, 8, 38, 55, 37, 48, -3, -7, -15, 1, 17, 11, 1, 42, 9, 36, 9, 20, 34, 40, -2, -13, 49, -39, 1, 39, -16, 39, -23, 2, 2, -8, -17, 1, 37, 7, -30, 58, 3, 8, 43, 33, -2, 41, 2, 28, 23, -10, 18, 28, 48, 5, 10, 21, -8, 4, 4, 58, 17, -29, 15, 11}, {4, 4, -15, 15, 13, 33, 15, -22, 8, -17, 32, 15, 35, 33, 30, 11, 42, 9, 18, 38, -12, 9, 4, 16, 15, 9, 23, -9, 8, 16, -4, 28, 25, -19, 3, 40, -23, 20, -23, -12, 28, 16, -7, 34, -14, -4, 8, -20, -20, -15, 9, -21, 26, 11, 30, 13, 40, -3, 19, -8, -20, -6, -30, -9}, {49, 16, 17, -23, -30, 14, -27, -25, 71, -76, 45, -5, 69, 16, 56, 40, -7, -28, 41, 47, 29, -75, -18, -29, -4, -7, -37, -72, 71, 41, -52, -5, -27, -23, -52, 12, -61, -18, -37, -57, 55, -69, 39, 11, 2, -57, 60, -69, -37, -98, -22, -84, 21, 36, 15, 10, -32, 19, -42, 61, 0, 14, -36, 27}, {19, -22, -42, 53, -36, 47, 16, -47, 41, -54, 57, -17, 73, -16, 12, -19, 76, -52, 24, 46, 4, -14, -22, 32, 33, 40, 12, -36, 81, 31, -15, -12, 1, 57, 69, -22, -63, -40, 31, 8, -9, 84, 54, -23, -30, -34, -1, -37, -29, -17, 80, -60, -6, -10, -50, 52, 20, -18, 6, 13, 13, -7, -26, -6}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
static const int32_t k2_nB0[64] __attribute__((aligned(16))) = {-27, 52, 630, -291, 307, -69, 728, 31, -345, 476, 378, 148, -47, 1333, 692, 543, 86, 95, -64, -323, 1394, -641, -924, 42, 418, -310, 531, 442, -303, 780, -425, 234, 29, 183, -114, -654, 581, 27, -129, 677, 69, -1317, -67, -282, -673, 240, 172, 612, 912, 105, -424, -184, 788, 151, -4, 222, -107, 349, 2, 630, -786, 272, -712, 446};
static const int16_t k2_nW1[64][12] __attribute__((aligned(16))) = {{5, 2, 2, -6, 8, 7, -14, -37, 6, 0, 0, 0}, {0, -10, -4, -9, -5, 15, -25, 9, -4, 0, 0, 0}, {-3, 5, -4, 16, -6, -27, 7, -3, 1, 0, 0, 0}, {1, -56, -23, -26, 4, 17, -17, 4, 2, 0, 0, 0}, {-21, 3, -48, 8, -34, 1, 19, 4, -5, 0, 0, 0}, {21, 6, -29, -3, -19, 13, -83, -32, -27, 0, 0, 0}, {-58, -41, 7, 5, -11, 0, 2, 6, 0, 0, 0, 0}, {-16, 14, -15, 14, -11, -39, 2, 4, 5, 0, 0, 0}, {13, -32, 25, -10, 16, -9, -3, -12, 7, 0, 0, 0}, {5, 2, 11, -5, 16, -86, 7, 8, 7, 0, 0, 0}, {15, -13, -13, -20, 5, 16, 10, -29, 15, 0, 0, 0}, {1, 0, -8, -13, -1, 12, 1, 2, -2, 0, 0, 0}, {31, -46, 35, -50, 31, 19, 16, -10, 18, 0, 0, 0}, {2, -3, -21, 6, -35, 12, -7, -9, -34, 0, 0, 0}, {1, -3, -6, -12, 3, 23, -3, -3, 4, 0, 0, 0}, {10, 1, -20, -5, -17, 17, -10, -9, -25, 0, 0, 0}, {4, 25, -45, -23, 28, 17, -4, 2, -12, 0, 0, 0}, {-25, 3, 27, 15, 34, -12, 14, 7, 4, 0, 0, 0}, {-12, 23, 0, -3, -6, 2, 4, -12, 10, 0, 0, 0}, {22, -47, 109, -42, 55, -9, -7, 21, 32, 0, 0, 0}, {3, 3, 5, 6, 8, 5, -11, -12, -29, 0, 0, 0}, {-15, 25, -5, 13, 5, -48, 18, 13, 16, 0, 0, 0}, {-7, 1, -6, 10, -4, -24, -2, 4, 5, 0, 0, 0}, {-9, -21, 2, -1, -29, 7, -11, -4, 0, 0, 0, 0}, {12, -17, -13, 0, -6, 12, -20, -31, -23, 0, 0, 0}, {15, -4, 6, -28, 9, 9, -10, -37, 2, 0, 0, 0}, {7, -15, 9, 8, -1, -4, -2, 4, -7, 0, 0, 0}, {-36, -1, -11, 13, -8, -9, -1, 11, 0, 0, 0, 0}, {11, -26, 0, -57, 13, 16, -5, -54, 15, 0, 0, 0}, {4, -40, -46, 0, -19, 7, -14, -15, -28, 0, 0, 0}, {-6, -4, -2, -11, -13, 26, 4, 3, 12, 0, 0, 0}, {5, -2, -13, 10, -43, -3, -6, -5, -4, 0, 0, 0}, {11, 0, -12, 0, 21, -7, -11, 9, -7, 0, 0, 0}, {-1, -6, -2, -20, 0, 17, -11, -10, 9, 0, 0, 0}, {11, -42, -38, -20, 11, 15, -16, 1, 17, 0, 0, 0}, {-1, -12, 12, -14, -28, 12, 3, 6, 21, 0, 0, 0}, {-29, 0, 17, 10, -3, -53, 6, 8, 12, 0, 0, 0}, {0, 5, 2, 8, 6, -26, -3, 6, -11, 0, 0, 0}, {-14, -1, 3, 22, -3, -23, 2, 13, 3, 0, 0, 0}, {-42, -15, -13, 5, -21, -5, 7, 15, 15, 0, 0, 0}, {-4, 5, -7, 11, -4, -11, 0, -1, -23, 0, 0, 0}, {-10, 47, 67, 72, -1, -33, 51, 29, 2, 0, 0, 0}, {19, -43, 17, 4, 15, 4, -19, -48, -18, 0, 0, 0}, {0, -4, -10, -15, 5, 16, 14, 8, 13, 0, 0, 0}, {-29, -17, 2, -4, -17, -4, 2, 4, 6, 0, 0, 0}, {-44, 47, 21, 12, -1, -16, 6, -13, -6, 0, 0, 0}, {7, 3, 7, -20, 8, 17, -3, -12, -10, 0, 0, 0}, {1, -17, 2, 12, 24, -30, -1, 5, 25, 0, 0, 0}, {-36, 14, 1, 5, -8, -13, -1, 5, -1, 0, 0, 0}, {-10, 7, -4, 19, -8, -27, 6, 9, 3, 0, 0, 0}, {10, 32, 14, -33, 12, 17, 19, 10, 9, 0, 0, 0}, {0, -8, 11, -10, 34, -73, 13, 17, 10, 0, 0, 0}, {19, -2, 7, -10, -26, 12, -8, 3, 3, 0, 0, 0}, {4, 0, 14, -23, 2, 10, -3, -1, -2, 0, 0, 0}, {-3, 6, -16, 15, -4, -24, -4, 4, -14, 0, 0, 0}, {11, 6, -25, 5, -24, 2, -24, -14, -11, 0, 0, 0}, {12, -3, 15, -10, -22, 12, -15, -11, -13, 0, 0, 0}, {-3, 3, -3, 12, -4, -13, 3, -3, -1, 0, 0, 0}, {-30, 19, -10, 9, -21, 5, -2, -7, -7, 0, 0, 0}, {10, -4, 11, -3, 11, 16, -26, -24, -55, 0, 0, 0}, {15, 1, 5, -7, 9, 6, 0, 6, -11, 0, 0, 0}, {1, 6, -2, -8, -11, 5, 4, -14, 7, 0, 0, 0}, {-13, -5, -2, -14, 0, 4, 11, 8, 7, 0, 0, 0}, {-3, 3, -15, -4, -11, 8, -6, 13, -15, 0, 0, 0}};
static const int32_t k2_nB1[12] __attribute__((aligned(16))) = {-237, -145, -524, 210, -942, 354, -545, -321, -48, 0, 0, 0};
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
    int16_t h1[64] __attribute__((aligned(16)));   /* katman 0: 6 -> 64 */
    for (int og = 0; og < 4; og++) {   /* 4 blok = 16 cikis ayni anda: bagimsiz biriktericiler */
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
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 64), g0, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 68), g0, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 72), g0, 1);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 76), g0, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 128), g0, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 132), g0, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 136), g0, 2);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 140), g0, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 192), g0, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 196), g0, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 200), g0, 3);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 204), g0, 3);
            const int16x4_t g1 = vld1_s16(h0 + 4);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 256), g1, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 260), g1, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 264), g1, 0);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 268), g1, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 320), g1, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 324), g1, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 328), g1, 1);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 332), g1, 1);
            a0 = vaddq_s32(a0, vld1q_s32(&k2_nB0[(16 * og + 0)]));
            a0 = vmaxq_s32(a0, vdupq_n_s32(0));
            a0 = vrshrq_n_s32(a0, 6);   /* (s + 2^5) >> 6, AP_RND */
            a0 = vminq_s32(a0, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 0), vmovn_s32(a0));
            a1 = vaddq_s32(a1, vld1q_s32(&k2_nB0[(16 * og + 4)]));
            a1 = vmaxq_s32(a1, vdupq_n_s32(0));
            a1 = vrshrq_n_s32(a1, 6);   /* (s + 2^5) >> 6, AP_RND */
            a1 = vminq_s32(a1, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 4), vmovn_s32(a1));
            a2 = vaddq_s32(a2, vld1q_s32(&k2_nB0[(16 * og + 8)]));
            a2 = vmaxq_s32(a2, vdupq_n_s32(0));
            a2 = vrshrq_n_s32(a2, 6);   /* (s + 2^5) >> 6, AP_RND */
            a2 = vminq_s32(a2, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 8), vmovn_s32(a2));
            a3 = vaddq_s32(a3, vld1q_s32(&k2_nB0[(16 * og + 12)]));
            a3 = vmaxq_s32(a3, vdupq_n_s32(0));
            a3 = vrshrq_n_s32(a3, 6);   /* (s + 2^5) >> 6, AP_RND */
            a3 = vminq_s32(a3, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 12), vmovn_s32(a3));
    }
    int32_t h2[12] __attribute__((aligned(16)));   /* katman 1: 64 -> 9 */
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
            const int16x4_t g8 = vld1_s16(h1 + 32);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 384), g8, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 388), g8, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 392), g8, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 396), g8, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 400), g8, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 404), g8, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 408), g8, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 412), g8, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 416), g8, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 420), g8, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 424), g8, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 428), g8, 3);
            const int16x4_t g9 = vld1_s16(h1 + 36);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 432), g9, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 436), g9, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 440), g9, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 444), g9, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 448), g9, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 452), g9, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 456), g9, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 460), g9, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 464), g9, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 468), g9, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 472), g9, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 476), g9, 3);
            const int16x4_t g10 = vld1_s16(h1 + 40);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 480), g10, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 484), g10, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 488), g10, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 492), g10, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 496), g10, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 500), g10, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 504), g10, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 508), g10, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 512), g10, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 516), g10, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 520), g10, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 524), g10, 3);
            const int16x4_t g11 = vld1_s16(h1 + 44);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 528), g11, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 532), g11, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 536), g11, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 540), g11, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 544), g11, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 548), g11, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 552), g11, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 556), g11, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 560), g11, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 564), g11, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 568), g11, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 572), g11, 3);
            const int16x4_t g12 = vld1_s16(h1 + 48);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 576), g12, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 580), g12, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 584), g12, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 588), g12, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 592), g12, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 596), g12, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 600), g12, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 604), g12, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 608), g12, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 612), g12, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 616), g12, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 620), g12, 3);
            const int16x4_t g13 = vld1_s16(h1 + 52);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 624), g13, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 628), g13, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 632), g13, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 636), g13, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 640), g13, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 644), g13, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 648), g13, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 652), g13, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 656), g13, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 660), g13, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 664), g13, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 668), g13, 3);
            const int16x4_t g14 = vld1_s16(h1 + 56);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 672), g14, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 676), g14, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 680), g14, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 684), g14, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 688), g14, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 692), g14, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 696), g14, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 700), g14, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 704), g14, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 708), g14, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 712), g14, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 716), g14, 3);
            const int16x4_t g15 = vld1_s16(h1 + 60);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 720), g15, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 724), g15, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 728), g15, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 732), g15, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 736), g15, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 740), g15, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 744), g15, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 748), g15, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 752), g15, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 756), g15, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 760), g15, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 764), g15, 3);
            a0 = vshlq_n_s32(a0, 2);
            a0 = vaddq_s32(a0, vld1q_s32(&k2_nB1[(0 + 0)]));
            vst1q_s32(h2 + (0 + 0), a0);
            a1 = vshlq_n_s32(a1, 2);
            a1 = vaddq_s32(a1, vld1q_s32(&k2_nB1[(0 + 4)]));
            vst1q_s32(h2 + (0 + 4), a1);
            a2 = vshlq_n_s32(a2, 2);
            a2 = vaddq_s32(a2, vld1q_s32(&k2_nB1[(0 + 8)]));
            vst1q_s32(h2 + (0 + 8), a2);
    }
    int best = 0;
    for (int k = 1; k < 9; k++) if (h2[k] > h2[best]) best = k;   /* esitlikte en kucuk */
    return best;
}
