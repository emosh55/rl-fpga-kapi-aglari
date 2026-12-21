/* Otomatik uretildi: gen/gen_klasik_neon.py. PendubotT6-v0 K-32x32_b8_m_s0 (bit 8). */
#pragma GCC target("fpu=neon")
#include <arm_neon.h>
#include <stdint.h>
#ifndef __ARM_NEON
#error "NEON acilamadi: #pragma GCC target(\"fpu=neon\") bu derleyicide calismadi"
#endif
#include "k4_neon.h"
static const float k4_nmu[6] = {-0.9319981932640076f, 0.06728004664182663f, 0.8448764085769653f, 0.04978138580918312f, 0.30027973651885986f, -0.6146763563156128f};
static const float k4_nsd[6] = {0.5519995093345642f, 0.2775332033634186f, 0.5271073579788208f, 0.29993754625320435f, 3.5052802562713623f, 3.8360207080841064f};
static const int16_t k4_nW0[8][32] __attribute__((aligned(16))) = {{-6, -20, -15, 23, 16, 2, 12, 28, 15, 33, 49, -28, -28, -18, 45, 0, 20, -44, -1, -15, 12, -26, 0, 19, -35, 11, 10, -29, -1, 4, 2, -25}, {-23, -3, -9, -2, -5, -29, 17, 4, 16, -2, -31, 1, -31, -18, -18, 6, 14, -4, 16, -15, -25, 14, -4, -9, -15, -21, 18, -2, 14, 38, 19, -26}, {-22, 44, -30, 36, 8, 35, 33, 18, -1, 17, 4, -12, -13, 13, -22, 10, -5, 35, -25, 19, 8, 40, -18, 8, 25, 8, -4, -3, -23, 7, -14, -38}, {10, 6, -3, 5, 26, -5, -21, -18, 3, 3, 28, 16, 29, -1, 17, -5, 20, 10, 2, 33, 11, -15, -25, 29, -5, 10, -12, -1, -8, 9, -22, 27}, {56, -27, 43, -4, 23, 57, -48, -15, 33, -20, 23, -31, -7, 19, -9, 43, -90, 32, 15, 54, 43, -9, -35, -21, 27, 20, -70, -102, -9, 10, -51, 29}, {25, -51, 14, 15, -27, 12, -7, -46, 22, -24, 20, -14, 47, -53, 27, -23, -13, 10, 14, 43, 1, -17, 12, 43, 14, 68, -24, -45, 55, 25, -41, 13}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
static const int32_t k4_nB0[32] __attribute__((aligned(16))) = {248, 106, -96, 646, 116, -12, 194, 232, -421, -28, 153, 222, -20, 408, -45, 159, -409, 549, 427, 218, 105, 552, 125, -461, 952, -60, 551, -119, 36, -400, 413, 187};
static const int16_t k4_nW1[32][32] __attribute__((aligned(16))) = {{8, 6, -1, -6, 3, -2, 0, -10, 11, 2, -8, -6, -60, -24, 6, -14, 0, 7, 7, 12, -3, -39, -12, -14, -27, -5, -15, -7, -4, 8, 12, -3}, {-5, -12, -4, 19, -3, -12, -2, -5, 3, 33, 3, -61, -24, 3, 5, -15, -5, -8, 16, -2, 19, 30, 4, -2, 34, -27, 16, -3, -14, -5, -17, 6}, {-28, -20, 3, 4, -29, 7, -5, -14, 13, 4, 2, 3, -10, 9, 7, 23, -7, -20, 11, 11, 15, -5, -3, 20, -2, -17, -2, -18, 1, 22, -28, -3}, {-26, -21, -6, 1, 4, -2, -6, 39, -11, 19, 2, 1, 13, 8, -6, 3, 36, 11, 7, 16, -2, 6, 39, 13, 2, 11, 13, -15, -6, 1, 16, 3}, {16, 12, 3, 2, 13, 0, -3, -2, -12, 2, -4, -50, -28, 5, 18, 6, 5, -4, 0, 5, 12, 11, -12, -84, 5, -9, -55, -6, 2, -9, -2, -6}, {2, -11, -2, -10, -15, 5, -3, -12, 1, 16, -4, -9, 7, 20, 7, -56, -24, 4, -24, 17, -81, -7, -12, -5, -19, 6, -17, -1, 35, -4, 30, -9}, {-20, 60, 4, 8, -4, 12, -5, 0, -25, 2, -6, -4, 18, 0, -2, 6, 4, -15, -16, -19, 2, 20, 1, 44, -12, 23, -11, -14, -23, -40, -6, 0}, {-12, -11, -6, 17, -22, 7, 0, 9, 3, 0, -4, 0, 1, 15, -2, 0, 1, -22, 0, -22, -17, 11, -2, -35, -12, -2, -23, 8, 8, -28, 10, 6}, {-48, -25, -1, -1, -17, 13, 0, -5, -3, -18, -2, 6, 17, -13, -20, 15, -3, 2, 19, 12, 9, -78, 2, -43, -32, -3, -23, -5, 15, 29, 1, -5}, {-10, 4, -4, -2, -68, -22, -6, 8, 4, -14, 4, 22, -12, 1, 14, 1, 1, -10, -4, 0, -11, 2, -1, 54, -5, -9, 10, 4, -10, -13, 16, 7}, {0, 14, -6, -8, -10, -12, -3, -3, -4, 1, 1, -13, -39, -13, -20, -5, 0, 19, -10, 9, -9, -12, -23, -5, 3, -24, 15, 13, -6, 5, -16, 11}, {-1, 2, 1, 18, 5, 7, -6, -28, 6, 10, -1, -14, -8, -5, 1, 9, 28, 2, 6, -2, -11, 11, 4, 4, 22, 6, 5, 14, 20, 4, -1, -10}, {-11, 19, 4, -18, 6, 10, -2, -13, 6, -17, -3, 15, -21, -14, 13, -4, 22, 36, -12, 23, 21, -12, 25, -1, 9, -8, 17, -11, 7, 9, -6, -8}, {3, 0, -3, 2, -13, 5, -1, 14, 4, 0, 1, -3, 14, -5, 8, 7, 15, 2, 5, -15, 3, 19, -1, -56, -19, -19, -13, -5, -3, 7, -14, 2}, {5, -8, -3, 14, -23, -6, -5, 14, 3, 0, -4, 12, -44, 1, -4, 3, 6, -4, -24, 3, -2, -33, -14, 7, -9, -32, 18, -2, -1, 11, 26, 8}, {-15, -15, -3, 1, -4, 7, 3, -3, -10, -11, -6, -3, 6, 4, -3, 18, 5, -2, 0, -12, 10, -7, 5, -44, 0, 2, -115, -12, -10, -1, -18, 0}, {0, 4, -6, 2, -32, 0, 1, -5, -20, 5, -1, -51, -22, 11, 5, -62, 6, -28, -47, -29, 5, 8, -29, -37, -4, 11, -51, 18, 10, -7, -41, -9}, {20, -5, 3, 0, 23, 4, 1, -40, 17, 14, 3, -64, 12, -17, 3, 6, 2, 9, -1, 7, 22, 7, 2, 7, 33, -31, 8, 23, -7, 18, -5, 18}, {4, 12, -1, 0, -3, 1, -1, 16, -5, 14, 1, 5, 6, 5, 5, 12, 5, 1, -17, 22, 18, -13, 26, 0, -3, 7, -3, -21, 6, 0, 29, -4}, {65, 13, -2, -23, 8, -6, -5, -18, 13, -28, -3, -57, -1, -9, 0, -10, -5, 18, -18, 18, 7, -25, -6, -11, 2, -36, -16, 3, -11, 8, 7, -7}, {12, 4, 2, -12, 6, 7, -1, 8, 1, 8, -4, -20, 12, 3, -4, -37, 23, 8, -11, 4, -11, -14, 0, -19, -13, 18, -14, 8, 5, -10, 27, -6}, {-17, 1, -1, 20, 13, 10, -7, 7, -13, 28, -3, 22, 9, 7, -6, 10, 9, 6, -2, -7, -36, 14, 10, 3, -8, 16, 4, 34, 5, 6, -3, 3}, {30, 2, -2, 15, -10, -14, -4, -4, 4, 8, -2, 11, -2, 19, 4, 13, -26, -12, 16, 5, 7, 6, -13, -4, 17, -11, 5, 14, 16, 25, -20, -3}, {26, -19, -4, -11, 17, -5, 1, -76, 15, -2, -5, 1, 1, 12, -2, 6, -3, 13, 7, 16, 21, -13, 13, 3, -24, -1, -16, 26, -4, 14, -3, 9}, {10, -8, -3, -4, 10, 26, -6, -5, 6, 20, -5, -30, 13, 14, 8, 6, 18, 25, 20, 19, -26, 2, 32, 7, 15, -3, 9, 7, 23, 23, 17, 6}, {2, 8, 2, -18, 6, 2, 3, -12, -10, -5, 0, 6, -2, -21, -14, 13, -40, -5, -11, 13, -9, -20, -3, 12, 7, -22, 6, -19, 1, -21, 9, -3}, {-28, -3, 1, 18, 0, -15, 0, 18, -15, 2, -7, 32, 8, 5, 11, -32, -7, -5, -2, -20, 12, 14, 17, 13, 12, 32, 7, 16, -8, -14, -11, -17}, {18, -5, 2, 24, -36, 1, -1, 13, -10, 3, 0, 5, 21, 2, -9, 21, -1, -27, 24, -35, 9, 38, 7, -8, -8, 32, 6, -1, 11, -3, -50, 4}, {-17, -41, -4, -20, 0, 10, -2, 30, -2, -10, 2, 5, -6, -13, -25, -10, -16, -6, -20, 5, 8, 0, -5, 18, -1, -8, -3, -14, -6, 4, 2, 17}, {-31, 17, -5, -1, 2, -7, -5, 10, 24, -1, -1, -12, -10, 18, -9, -15, 5, 13, -8, 14, -20, -14, 8, 3, 20, 10, -25, 37, 9, -3, 11, 3}, {-11, -5, -2, 12, -39, -17, -1, 7, 14, -17, -3, 7, -4, -11, -5, -5, -11, -36, 9, -30, 9, 1, 2, -3, 4, 26, 2, -18, -7, -2, -15, -12}, {8, 11, -6, -10, 26, 9, 1, -2, 13, -36, 1, 13, -46, -13, 10, -24, 0, 27, 2, 21, -4, -33, 0, -12, 1, 3, 0, -4, -11, 13, 31, 12}};
static const int32_t k4_nB1[32] __attribute__((aligned(16))) = {-314, -12, 29, 210, 467, 414, 78, -92, -144, 651, 7, -192, 600, 470, 101, 268, 326, 476, 455, 133, 77, 293, 748, 264, 894, 265, 336, 342, 479, 436, -71, -55};
static const int16_t k4_nW2[32][12] __attribute__((aligned(16))) = {{4, 1, 5, -20, 5, 3, -2, 4, -3, 0, 0, 0}, {5, -7, 8, -1, -5, -1, 13, 4, 6, 0, 0, 0}, {-2, -1, -3, 0, -1, 0, 1, -3, 2, 0, 0, 0}, {1, 2, 2, 3, -1, -24, 5, 5, -1, 0, 0, 0}, {13, -35, -41, -1, -26, 8, -56, -32, -84, 0, 0, 0}, {0, -3, -1, 4, 6, 6, -3, -11, -5, 0, 0, 0}, {-1, 2, -1, -1, -3, -2, -2, -3, -3, 0, 0, 0}, {-10, 3, -7, -3, -3, 6, 0, 9, 6, 0, 0, 0}, {2, 5, 7, -9, -1, -5, 6, -8, 5, 0, 0, 0}, {-7, 17, 1, 3, -2, 1, -14, -8, -26, 0, 0, 0}, {-4, 1, -2, 1, 2, -1, -1, -1, -1, 0, 0, 0}, {-9, -4, -8, -4, -3, -12, 4, 7, 9, 0, 0, 0}, {-44, -10, 11, 9, 0, -9, -1, 4, 9, 0, 0, 0}, {-14, -1, 3, -1, 8, -12, -2, 7, 0, 0, 0, 0}, {4, 2, -5, 9, -14, -1, 1, -4, -6, 0, 0, 0}, {6, 5, 2, 9, 0, -11, 4, -8, -2, 0, 0, 0}, {2, 3, -28, 4, -32, 4, -9, 1, -32, 0, 0, 0}, {7, -13, -1, -6, 4, 9, -10, -5, -6, 0, 0, 0}, {-14, 5, 3, 4, -5, -6, 5, -2, -2, 0, 0, 0}, {9, -31, 6, -22, 7, 8, 2, 0, 8, 0, 0, 0}, {-5, -7, -2, -10, -14, 7, 4, 6, 11, 0, 0, 0}, {-7, 4, 2, 9, 14, -26, 9, 9, 10, 0, 0, 0}, {-19, -7, -1, 3, -8, 2, 4, -3, 1, 0, 0, 0}, {7, -18, -20, -10, 8, 8, -9, -6, 1, 0, 0, 0}, {-18, -15, -1, 4, -6, 4, -9, -7, 4, 0, 0, 0}, {10, 1, -2, 1, 0, -52, 1, -2, 4, 0, 0, 0}, {3, -8, -12, -5, -3, 11, -5, 8, 5, 0, 0, 0}, {-7, -8, -15, 2, -18, 1, -8, 8, 7, 0, 0, 0}, {6, 5, 7, 3, 6, 1, -2, -6, -14, 0, 0, 0}, {6, 5, 1, -2, 6, 4, -5, -26, 3, 0, 0, 0}, {9, -12, 6, -32, 5, 10, 5, 11, 11, 0, 0, 0}, {2, 8, -9, 1, -1, 5, -2, -3, -9, 0, 0, 0}};
static const int32_t k4_nB2[12] __attribute__((aligned(16))) = {-22, 77, -73, 510, -768, 128, -1461, -247, -286, 0, 0, 0};
int k4_policy_neon(const float *x)
{
    float t[8] __attribute__((aligned(16)));
    for (int i = 0; i < 6; i++) t[i] = (x[i] - k4_nmu[i]) / k4_nsd[i];   /* skaler VFP, skaler kodla ayni */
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
            a0 = vaddq_s32(a0, vld1q_s32(&k4_nB0[(16 * og + 0)]));
            a0 = vmaxq_s32(a0, vdupq_n_s32(0));
            a0 = vrshrq_n_s32(a0, 6);   /* (s + 2^5) >> 6, AP_RND */
            a0 = vminq_s32(a0, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 0), vmovn_s32(a0));
            a1 = vaddq_s32(a1, vld1q_s32(&k4_nB0[(16 * og + 4)]));
            a1 = vmaxq_s32(a1, vdupq_n_s32(0));
            a1 = vrshrq_n_s32(a1, 6);   /* (s + 2^5) >> 6, AP_RND */
            a1 = vminq_s32(a1, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 4), vmovn_s32(a1));
            a2 = vaddq_s32(a2, vld1q_s32(&k4_nB0[(16 * og + 8)]));
            a2 = vmaxq_s32(a2, vdupq_n_s32(0));
            a2 = vrshrq_n_s32(a2, 6);   /* (s + 2^5) >> 6, AP_RND */
            a2 = vminq_s32(a2, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 8), vmovn_s32(a2));
            a3 = vaddq_s32(a3, vld1q_s32(&k4_nB0[(16 * og + 12)]));
            a3 = vmaxq_s32(a3, vdupq_n_s32(0));
            a3 = vrshrq_n_s32(a3, 6);   /* (s + 2^5) >> 6, AP_RND */
            a3 = vminq_s32(a3, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 12), vmovn_s32(a3));
    }
    int16_t h2[32] __attribute__((aligned(16)));   /* katman 1: 32 -> 32 */
    for (int og = 0; og < 2; og++) {   /* 4 blok = 16 cikis ayni anda: bagimsiz biriktericiler */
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
            const int16x4_t g1 = vld1_s16(h1 + 4);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 128), g1, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 132), g1, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 136), g1, 0);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 140), g1, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 160), g1, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 164), g1, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 168), g1, 1);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 172), g1, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 192), g1, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 196), g1, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 200), g1, 2);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 204), g1, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 224), g1, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 228), g1, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 232), g1, 3);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 236), g1, 3);
            const int16x4_t g2 = vld1_s16(h1 + 8);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 256), g2, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 260), g2, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 264), g2, 0);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 268), g2, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 288), g2, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 292), g2, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 296), g2, 1);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 300), g2, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 320), g2, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 324), g2, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 328), g2, 2);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 332), g2, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 352), g2, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 356), g2, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 360), g2, 3);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 364), g2, 3);
            const int16x4_t g3 = vld1_s16(h1 + 12);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 384), g3, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 388), g3, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 392), g3, 0);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 396), g3, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 416), g3, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 420), g3, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 424), g3, 1);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 428), g3, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 448), g3, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 452), g3, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 456), g3, 2);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 460), g3, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 480), g3, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 484), g3, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 488), g3, 3);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 492), g3, 3);
            const int16x4_t g4 = vld1_s16(h1 + 16);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 512), g4, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 516), g4, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 520), g4, 0);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 524), g4, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 544), g4, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 548), g4, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 552), g4, 1);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 556), g4, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 576), g4, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 580), g4, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 584), g4, 2);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 588), g4, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 608), g4, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 612), g4, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 616), g4, 3);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 620), g4, 3);
            const int16x4_t g5 = vld1_s16(h1 + 20);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 640), g5, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 644), g5, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 648), g5, 0);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 652), g5, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 672), g5, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 676), g5, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 680), g5, 1);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 684), g5, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 704), g5, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 708), g5, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 712), g5, 2);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 716), g5, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 736), g5, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 740), g5, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 744), g5, 3);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 748), g5, 3);
            const int16x4_t g6 = vld1_s16(h1 + 24);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 768), g6, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 772), g6, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 776), g6, 0);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 780), g6, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 800), g6, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 804), g6, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 808), g6, 1);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 812), g6, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 832), g6, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 836), g6, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 840), g6, 2);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 844), g6, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 864), g6, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 868), g6, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 872), g6, 3);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 876), g6, 3);
            const int16x4_t g7 = vld1_s16(h1 + 28);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 896), g7, 0);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 900), g7, 0);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 904), g7, 0);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 908), g7, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 928), g7, 1);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 932), g7, 1);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 936), g7, 1);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 940), g7, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 960), g7, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 964), g7, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 968), g7, 2);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 972), g7, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 992), g7, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 996), g7, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 1000), g7, 3);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 1004), g7, 3);
            a0 = vshlq_n_s32(a0, 1);
            a0 = vaddq_s32(a0, vld1q_s32(&k4_nB1[(16 * og + 0)]));
            a0 = vmaxq_s32(a0, vdupq_n_s32(0));
            a0 = vrshrq_n_s32(a0, 7);   /* (s + 2^6) >> 7, AP_RND */
            a0 = vminq_s32(a0, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h2 + (16 * og + 0), vmovn_s32(a0));
            a1 = vshlq_n_s32(a1, 1);
            a1 = vaddq_s32(a1, vld1q_s32(&k4_nB1[(16 * og + 4)]));
            a1 = vmaxq_s32(a1, vdupq_n_s32(0));
            a1 = vrshrq_n_s32(a1, 7);   /* (s + 2^6) >> 7, AP_RND */
            a1 = vminq_s32(a1, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h2 + (16 * og + 4), vmovn_s32(a1));
            a2 = vshlq_n_s32(a2, 1);
            a2 = vaddq_s32(a2, vld1q_s32(&k4_nB1[(16 * og + 8)]));
            a2 = vmaxq_s32(a2, vdupq_n_s32(0));
            a2 = vrshrq_n_s32(a2, 7);   /* (s + 2^6) >> 7, AP_RND */
            a2 = vminq_s32(a2, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h2 + (16 * og + 8), vmovn_s32(a2));
            a3 = vshlq_n_s32(a3, 1);
            a3 = vaddq_s32(a3, vld1q_s32(&k4_nB1[(16 * og + 12)]));
            a3 = vmaxq_s32(a3, vdupq_n_s32(0));
            a3 = vrshrq_n_s32(a3, 7);   /* (s + 2^6) >> 7, AP_RND */
            a3 = vminq_s32(a3, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h2 + (16 * og + 12), vmovn_s32(a3));
    }
    int32_t h3[12] __attribute__((aligned(16)));   /* katman 2: 32 -> 9 */
    {
            const int16_t *w = &k4_nW2[0][0];
            int32x4_t a0 = vdupq_n_s32(0);
            int32x4_t a1 = vdupq_n_s32(0);
            int32x4_t a2 = vdupq_n_s32(0);
            const int16x4_t g0 = vld1_s16(h2 + 0);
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
            const int16x4_t g1 = vld1_s16(h2 + 4);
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
            const int16x4_t g2 = vld1_s16(h2 + 8);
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
            const int16x4_t g3 = vld1_s16(h2 + 12);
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
            const int16x4_t g4 = vld1_s16(h2 + 16);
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
            const int16x4_t g5 = vld1_s16(h2 + 20);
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
            const int16x4_t g6 = vld1_s16(h2 + 24);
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
            const int16x4_t g7 = vld1_s16(h2 + 28);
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
            a0 = vaddq_s32(a0, vld1q_s32(&k4_nB2[(0 + 0)]));
            vst1q_s32(h3 + (0 + 0), a0);
            a1 = vshlq_n_s32(a1, 3);
            a1 = vaddq_s32(a1, vld1q_s32(&k4_nB2[(0 + 4)]));
            vst1q_s32(h3 + (0 + 4), a1);
            a2 = vshlq_n_s32(a2, 3);
            a2 = vaddq_s32(a2, vld1q_s32(&k4_nB2[(0 + 8)]));
            vst1q_s32(h3 + (0 + 8), a2);
    }
    int best = 0;
    for (int k = 1; k < 9; k++) if (h3[k] > h3[best]) best = k;   /* esitlikte en kucuk */
    return best;
}
