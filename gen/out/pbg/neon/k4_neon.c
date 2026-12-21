/* Otomatik uretildi: gen/gen_klasik_neon.py. PendubotT6R-v0 K-32x32_b8_m_s0 (bit 8). */
#pragma GCC target("fpu=neon")
#include <arm_neon.h>
#include <stdint.h>
#ifndef __ARM_NEON
#error "NEON acilamadi: #pragma GCC target(\"fpu=neon\") bu derleyicide calismadi"
#endif
#include "k4_neon.h"
static const float k4_nmu[6] = {-0.8480518460273743f, 0.05381377413868904f, 0.6940946578979492f, 0.013298399746418f, 0.31432393193244934f, 0.05110854655504227f};
static const float k4_nsd[6] = {0.5280147790908813f, 0.30108967423439026f, 0.4840269982814789f, 0.28951382637023926f, 4.394373416900635f, 8.179339408874512f};
static const int16_t k4_nW0[8][32] __attribute__((aligned(16))) = {{-25, 33, -48, -1, 2, 22, 18, -15, -8, 5, -9, -28, 0, -4, 14, 22, 15, -20, 0, -22, 13, -18, 55, -23, -11, -2, -21, -29, -12, -44, -8, -1}, {-5, -21, -8, -1, 15, -1, 16, 3, 33, -25, -29, -9, -26, -4, -12, 10, -7, -3, 15, -15, -28, 1, -7, 0, -15, -15, 16, -17, -9, 17, 14, -11}, {-21, 19, -34, 20, -9, 24, 30, 29, 4, -32, 5, 10, 2, -14, -5, -23, -9, 22, -30, 7, 19, 44, -15, -22, 23, -2, -7, 16, -9, 2, -16, -27}, {-1, 16, -9, 7, 28, -21, -18, -16, -13, 4, 28, 21, 25, 4, -4, 6, 30, 3, -10, 22, -1, -2, -2, 5, -3, 13, -16, -11, 10, 15, -19, 23}, {29, 24, 13, -30, 24, 30, -60, 44, -34, 25, 48, 24, 28, 71, 87, -37, -51, 56, -17, 59, 22, 10, -22, -34, 37, 45, -40, -32, 39, -38, -47, 21}, {-24, -33, 5, 30, -24, 49, -41, -66, 4, -27, 35, -13, 65, -44, 12, -51, 39, 42, 23, 60, -6, -23, -1, 59, 30, 58, -65, -44, 84, -3, -69, -34}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
static const int32_t k4_nB0[32] __attribute__((aligned(16))) = {258, -45, 247, 1144, -181, -127, -432, 250, -299, -713, -240, 486, 179, 242, -408, 55, -136, 280, 483, -82, -415, 383, 247, 107, 394, 366, 351, 333, 411, 142, 349, -398};
static const int16_t k4_nW1[32][32] __attribute__((aligned(16))) = {{3, 5, -7, -6, -7, 12, 9, -6, -7, 2, 1, -21, 0, -15, 8, 20, -8, -10, -4, -6, -6, -18, -9, -13, 2, -19, -3, 4, -25, 21, 2, 4}, {-49, -7, -22, 33, 12, 3, -23, 4, -46, -1, 30, -13, -14, 10, 17, 6, 5, 2, 20, 15, -7, 8, 9, 4, -4, 27, -7, -7, 21, -4, 2, 2}, {-7, 2, 11, -11, -26, 5, -6, -2, -1, 4, 10, 6, 11, 9, 18, 10, -1, -25, -14, 21, 7, -5, -11, 12, 22, 33, -5, -5, -2, 19, 0, -5}, {6, 4, -1, 3, 6, -4, 7, 10, -33, 3, 14, 2, -3, 26, 2, 17, -20, 21, 19, 15, -7, 20, 15, 13, 17, -7, 19, 4, -14, 2, 2, 16}, {-15, 8, 2, 1, 0, -19, 14, 22, 11, 2, -16, 4, 4, -10, -8, -6, 18, -39, 18, 5, 11, 11, 2, 9, -27, 9, 9, -5, -1, -6, -6, -4}, {-19, 13, -9, -7, -10, -19, -14, 2, 2, -2, -17, 2, -3, 17, 31, -9, 13, 21, 7, 22, 5, -11, 26, 24, -50, 11, 0, 21, 29, 14, -1, -2}, {9, -55, -13, 32, 13, -28, 10, -15, 10, -6, 23, 16, 7, 11, -3, -18, -36, 14, -26, 3, 2, 6, 2, -46, -7, -103, -8, -11, -46, -20, -4, -34}, {-17, -12, -5, 18, 6, 10, -2, 11, 23, 3, -12, -5, 13, -8, 12, -6, 26, -22, 5, -3, -10, 13, -29, -34, -31, 22, -31, 3, 31, -2, -5, 3}, {10, -16, 14, 29, 3, -12, 23, -6, 11, -3, 15, -4, -2, -11, -14, 14, -30, -31, 12, -24, 26, 7, 32, -21, -1, -22, 9, -1, -39, -6, 2, 12}, {-3, -52, -35, 18, -43, 6, -19, 6, -11, -2, 1, -31, -7, -50, 3, 2, -5, -42, 5, 8, 2, -11, -15, -16, 2, 6, -10, 12, -24, 0, -9, 13}, {-9, 16, 5, 15, 1, -8, -22, -25, 8, -3, 19, -46, 0, 24, 29, -26, -9, -11, -18, 4, -2, -51, -21, 0, -14, -59, 6, -3, 18, -13, -1, -26}, {8, 4, 22, -1, 6, -7, -26, 2, 17, 2, -5, -3, -21, 11, -2, -8, 3, 12, 5, -5, 7, 2, -4, 13, 14, 12, 9, 20, 15, 4, -5, 10}, {9, 10, -30, -23, 9, -2, 0, -28, 11, 4, -13, -4, -1, -44, -5, -33, -7, 10, -44, 8, 4, -59, -2, 12, 0, -37, -14, 1, 16, -1, -9, -1}, {-15, -7, -16, -4, -17, 15, 15, -5, -16, -5, 0, -25, 15, 5, 16, 7, 9, -17, -15, -2, -23, -9, -13, -46, 16, -58, 7, 3, -1, 18, -4, 17}, {38, -69, 1, 37, -22, -6, -9, 13, 4, 0, -29, -25, 5, 8, -10, -14, -3, -57, -26, 9, 1, -23, -30, -15, -8, -92, -5, 17, -3, -6, -6, 1}, {13, -5, -3, 2, 12, -56, 29, -1, -15, 2, -10, 31, -2, -6, -15, 6, 10, -50, 8, -24, 26, -6, 15, -27, -14, -53, -6, -32, 9, -9, -2, 6}, {-10, -10, -29, -8, -10, 8, 25, 4, -72, -5, -50, 9, 15, -5, -1, -6, -27, -31, -16, -2, -5, -6, 4, -6, -8, -37, -22, 4, -23, 4, -1, -13}, {5, 22, 13, -11, -19, 2, -6, -17, -23, -4, 15, -8, -1, -20, 17, 3, 22, 12, 6, -9, 16, -13, 11, 12, 11, 11, 25, -4, 27, 13, -5, -18}, {4, 16, -42, -8, 22, 20, 17, 16, 7, -6, 22, -1, 14, -9, -3, 6, 7, 9, -25, -3, 8, 9, 14, 15, 5, 13, -7, 0, 7, 0, -4, 13}, {23, 38, 15, -23, -26, 4, -10, -18, -17, -4, -16, -6, 5, -71, -1, -53, 5, -2, -44, 16, 13, -35, -14, 18, -1, 30, 8, -7, 22, -5, -6, -3}, {9, 4, 15, 9, 8, -15, 8, -18, 1, -4, -14, -2, -7, -19, 14, 28, 12, -5, 22, 1, -4, -10, -16, -2, -10, 11, 14, 8, 0, 8, 0, 15}, {-16, -4, 21, 17, 7, 38, -59, 10, -9, 2, 24, 1, 23, 10, 9, 11, 2, 1, 13, -8, -10, 4, -2, -5, -18, 15, 17, -14, 8, 23, 1, -9}, {8, -23, -18, -38, 2, -1, -2, 9, 5, -1, 3, 21, -2, 4, -10, -6, 18, -6, 0, 6, -8, 14, -6, 3, 1, -2, -17, 17, 10, 6, -10, -11}, {-3, -3, -93, 1, -4, -1, 12, -7, 21, -4, -11, 14, 24, -14, -2, 5, 9, -9, -55, 25, -21, -16, -26, -15, -11, -72, -18, -14, 4, -7, 0, -7}, {1, 22, 14, -4, 11, 9, -10, -33, 21, -5, 22, 0, 10, 11, 8, -3, 13, 22, -5, 3, -4, -10, 9, 7, 8, 12, 41, -16, 13, 22, 2, 13}, {10, 19, 25, -13, -9, -1, 10, -29, -6, -1, -10, 19, 5, -25, -9, -43, 10, 4, -10, 7, 25, -36, 30, 15, 10, 12, 20, -8, 15, 20, -3, 18}, {4, -37, 14, 23, 10, 11, 8, 14, 11, -1, -13, 14, -24, 8, 8, 14, -18, -18, 20, -20, 10, 23, 20, -14, 19, -1, -38, 17, -47, -38, 3, -11}, {5, -7, -3, 28, 21, 17, -13, 13, 3, -3, -13, -15, -5, 7, 10, 18, -17, -1, 0, -12, 9, 29, -5, 3, -1, -15, 1, 2, 10, -2, -3, -11}, {12, 8, -41, -50, 14, 6, 3, 6, 20, 0, 13, 31, 13, -27, -22, -46, 16, 3, -24, 8, 9, -37, 1, 14, 2, -9, -23, -6, 19, 33, -1, 17}, {22, 2, 12, 6, 11, 2, -15, 2, -67, -6, 7, 15, -1, 20, 6, 11, -12, -20, 19, 21, 0, 8, 17, 1, 15, -6, 4, 6, -7, 9, -4, 12}, {11, -52, -30, 4, -43, -1, 12, 25, -2, -6, -15, 11, 0, -47, -8, 4, -10, -53, 3, -18, 10, 26, -1, -17, 18, -24, -59, 16, -16, -19, 2, -15}, {-18, 17, 5, -10, 19, 7, -6, -4, -7, -3, -12, -38, -37, 16, 10, 1, 22, 17, -2, -8, 7, -11, 3, 29, -6, 47, 12, 1, -8, 7, 0, -6}};
static const int32_t k4_nB1[32] __attribute__((aligned(16))) = {-171, 401, 377, -101, 361, 403, -147, 256, -299, -17, 435, 44, 227, 564, 255, 323, 25, 446, 360, 209, 44, 191, 157, 494, 12, 151, 563, -28, 71, 95, -266, 363};
static const int16_t k4_nW2[32][12] __attribute__((aligned(16))) = {{0, 2, 0, -21, 9, -1, 3, 6, 5, 0, 0, 0}, {2, -35, 9, -21, -2, 7, 0, 1, 14, 0, 0, 0}, {0, -10, -11, 16, -1, 8, -65, -42, -46, 0, 0, 0}, {-2, -4, 4, 8, 4, -27, 6, 0, 6, 0, 0, 0}, {-9, 13, -8, 2, 1, 10, -27, -2, -11, 0, 0, 0}, {-5, 5, 6, -6, 2, 12, 3, -6, 1, 0, 0, 0}, {9, -10, -33, -6, -6, 14, -4, -2, -2, 0, 0, 0}, {-13, 9, 6, 7, -6, -10, 7, 5, 7, 0, 0, 0}, {2, 5, -21, -17, 8, -8, -5, 3, 10, 0, 0, 0}, {-1, 2, 0, 2, 0, -1, 0, -2, -2, 0, 0, 0}, {-19, 16, 2, -2, 0, 11, -11, -3, -17, 0, 0, 0}, {3, 3, -7, -8, 10, -11, -1, 9, -2, 0, 0, 0}, {-9, -7, 8, 3, -4, -4, 9, -1, 6, 0, 0, 0}, {-24, -16, -16, 5, 5, 12, -5, 10, -31, 0, 0, 0}, {4, 10, -3, 7, -5, 1, 3, 0, -17, 0, 0, 0}, {14, 17, 2, -1, -3, -14, 0, 4, -8, 0, 0, 0}, {8, 1, -1, -8, -22, 5, 2, -1, 0, 0, 0, 0}, {-20, -28, -3, -27, 11, 10, -46, 0, 32, 0, 0, 0}, {-35, 1, -9, 5, 9, 0, 11, -5, -4, 0, 0, 0}, {2, -14, 6, -13, 4, 2, -3, 10, -1, 0, 0, 0}, {6, -16, -6, -5, 2, 2, 4, 2, 5, 0, 0, 0}, {0, 5, 22, 9, -6, -28, 4, 6, 0, 0, 0, 0}, {-17, -1, 5, 9, -3, -1, -13, -8, 11, 0, 0, 0}, {7, -2, -5, -20, 1, 9, -25, -19, 12, 0, 0, 0}, {-4, -10, -22, 7, -2, 2, 2, -5, 10, 0, 0, 0}, {-27, 12, -41, -3, 22, -6, -55, -26, -38, 0, 0, 0}, {-12, -39, 5, 11, 6, 6, -16, -39, -7, 0, 0, 0}, {-2, 3, -11, 2, -7, 6, -2, 5, 3, 0, 0, 0}, {7, -4, 5, -3, 12, -2, -11, -2, -23, 0, 0, 0}, {4, -6, 5, 0, 0, -1, -11, -31, 5, 0, 0, 0}, {1, -3, 0, -2, 1, 1, 2, -1, 0, 0, 0, 0}, {6, -15, 4, -5, 1, 0, -11, 18, -1, 0, 0, 0}};
static const int32_t k4_nB2[12] __attribute__((aligned(16))) = {-17, 442, -208, 383, 149, 5, -229, -105, -157, 0, 0, 0};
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
