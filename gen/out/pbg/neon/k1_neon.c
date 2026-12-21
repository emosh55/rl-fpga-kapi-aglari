/* Otomatik uretildi: gen/gen_klasik_neon.py. PendubotT6R-v0 K-64_b8_m_s0 (bit 8). */
#pragma GCC target("fpu=neon")
#include <arm_neon.h>
#include <stdint.h>
#ifndef __ARM_NEON
#error "NEON acilamadi: #pragma GCC target(\"fpu=neon\") bu derleyicide calismadi"
#endif
#include "k1_neon.h"
static const float k1_nmu[6] = {-0.8480518460273743f, 0.05381377413868904f, 0.6940946578979492f, 0.013298399746418f, 0.31432393193244934f, 0.05110854655504227f};
static const float k1_nsd[6] = {0.5280147790908813f, 0.30108967423439026f, 0.4840269982814789f, 0.28951382637023926f, 4.394373416900635f, 8.179339408874512f};
static const int16_t k1_nW0[8][64] __attribute__((aligned(16))) = {{2, 17, -9, 3, 12, -2, 16, 11, -20, 9, 0, -4, -7, 13, -4, 8, -9, -21, 26, 6, -8, 4, 10, -4, -28, -2, -12, -12, -21, -34, 7, -3, -35, -29, 0, 20, -5, -5, -25, -20, -4, 2, -21, -11, -14, -14, -15, -14, 21, -6, 18, -3, 9, 13, 4, -5, -12, 3, 1, -8, 0, -5, 1, -27}, {-16, -13, -14, -7, -2, -1, 9, -18, -8, -3, -13, -14, -13, -10, -14, -2, 0, 1, 3, -7, -15, 2, -5, -10, -6, -13, 8, -13, -8, 7, 10, 0, -2, -12, 20, 8, 15, -4, -6, 8, -14, 3, -12, 0, 2, -4, -12, 12, -11, -11, -9, 11, 11, -10, 11, -9, -13, 2, 16, 1, 11, 12, -3, -5}, {-5, 24, -7, 39, 15, 38, 31, 14, 11, -12, 6, 2, 4, 0, -4, 5, -9, 14, 2, 15, 17, 17, -3, 12, 16, -3, -1, 8, -15, 4, -10, -15, -13, 0, 10, -4, 9, 1, 4, 17, 4, 17, 18, 23, 28, 44, 0, 9, 18, 5, -5, 16, 6, 27, -9, -3, 11, 0, -8, 12, 12, -18, 12, -8}, {-5, 0, -8, 2, 2, -10, -7, -3, 6, -7, 10, 13, 17, 4, 8, 7, 13, 4, -5, 7, 10, -11, -13, 12, -6, 12, -11, 3, 11, 1, -15, 12, 2, 7, -8, 8, -15, 3, -10, -15, 8, 8, 13, 4, -19, -1, 7, -7, -4, -7, 9, -16, 13, 12, 14, 8, 15, -2, 0, -6, -1, -2, 8, 19}, {35, 12, 14, 10, -17, 10, -8, 6, 41, 5, 31, -4, 35, 20, 35, -24, -19, 3, 4, 45, 38, 3, -36, 20, 31, 37, -37, -24, 27, 33, -2, 9, 7, 10, -48, -27, -44, 49, 14, -22, 40, -29, 26, 37, 25, -15, 47, -28, 22, -26, -16, -32, -25, 26, -1, 27, 30, 53, -26, 16, -30, -25, 36, 7}, {5, -9, -23, 34, -40, -29, 17, -24, 31, -40, 37, -41, 54, 14, -10, 10, 25, -28, -5, 33, -15, -69, 9, 75, -5, 55, -46, -12, 41, 10, -17, -33, -35, 24, 14, 5, -62, -14, 30, 23, -29, 25, 52, 2, -7, -3, -17, -14, 21, -13, 30, -58, -2, -2, -11, 33, 33, -34, 9, 40, -37, -11, -29, 10}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
static const int32_t k1_nB0[64] __attribute__((aligned(16))) = {405, -512, 413, 56, 161, 334, 31, 33, 651, 7, 653, -328, -124, 1014, 229, 1302, -240, 897, 245, -418, 50, 68, -496, 64, 497, 393, -268, 97, 330, -110, -250, 257, 325, -183, 573, -697, -374, -68, -1781, 132, 141, -755, -584, 26, -558, -518, -439, 834, 150, -157, 219, -293, 444, -711, -189, 620, -993, 97, 491, -101, -856, -114, -314, 492};
static const int16_t k1_nW1[64][12] __attribute__((aligned(16))) = {{-10, 14, 4, -2, 15, 7, -8, -19, -6, 0, 0, 0}, {-8, -8, 15, 7, -1, -3, -18, 2, -28, 0, 0, 0}, {-8, 8, 6, 19, -3, -11, 7, 4, -4, 0, 0, 0}, {-29, 5, -7, 17, -1, -4, 38, 23, 10, 0, 0, 0}, {-34, -12, -8, -3, 11, 0, 16, 6, -3, 0, 0, 0}, {8, 15, -6, -10, 0, 22, -10, -20, -20, 0, 0, 0}, {-37, 2, -19, 9, 3, 3, 11, 1, -2, 0, 0, 0}, {9, 6, -1, 0, -10, 0, -9, 9, -22, 0, 0, 0}, {10, -41, 5, -11, 1, 6, -33, -87, 28, 0, 0, 0}, {-7, -11, -3, 7, -37, -9, 0, 11, 8, 0, 0, 0}, {16, -58, 1, -9, 2, 1, -58, -31, -6, 0, 0, 0}, {8, 13, -1, -7, -45, -15, 4, -4, 13, 0, 0, 0}, {8, -103, 8, -74, -7, 4, -53, -4, 13, 0, 0, 0}, {2, -8, 2, 0, 6, 7, -7, -24, 14, 0, 0, 0}, {-2, -6, 6, -14, -5, 15, -1, 5, -5, 0, 0, 0}, {-8, -10, 3, 14, 3, 11, -33, -7, -6, 0, 0, 0}, {-1, -24, 9, 6, -15, 3, 8, 7, 2, 0, 0, 0}, {-26, 11, 6, 2, 9, -7, 7, 10, -7, 0, 0, 0}, {9, 5, -11, -2, -7, 1, 1, -1, 4, 0, 0, 0}, {6, -4, 2, 25, -49, -9, 32, 20, -12, 0, 0, 0}, {5, 6, -11, 12, 3, 14, -2, -18, -67, 0, 0, 0}, {9, 8, 4, 8, 14, -54, 3, 5, 2, 0, 0, 0}, {4, -5, -7, -15, -12, 8, 2, 8, 10, 0, 0, 0}, {10, -17, 1, -72, 2, 12, -51, 3, -10, 0, 0, 0}, {-10, 2, 6, 3, -3, 15, 4, -12, -22, 0, 0, 0}, {11, -98, 9, -60, 0, 3, 39, -19, 11, 0, 0, 0}, {4, -4, 14, -1, -25, -80, 7, 13, 10, 0, 0, 0}, {0, 11, -2, 7, -2, 6, -4, -3, -18, 0, 0, 0}, {2, 6, 17, -46, -1, 5, -15, -25, 6, 0, 0, 0}, {-3, 22, 7, -6, 6, 4, -11, -53, -4, 0, 0, 0}, {-2, -1, -24, -6, -1, 2, 6, 13, 4, 0, 0, 0}, {16, 0, -8, 8, -12, 1, -2, -11, -9, 0, 0, 0}, {8, 9, -19, 11, -5, 9, 0, -12, -13, 0, 0, 0}, {-3, -5, 5, 7, 21, -3, -26, -17, 5, 0, 0, 0}, {-12, -9, 48, 11, -14, -25, -5, 15, 9, 0, 0, 0}, {-4, -6, -6, -21, 17, 18, -9, 7, -4, 0, 0, 0}, {11, -1, 58, 5, -47, -120, 6, 1, 10, 0, 0, 0}, {6, 7, 1, -4, -38, 6, 6, 19, -18, 0, 0, 0}, {16, 13, -15, -38, -7, -13, -14, 6, 6, 0, 0, 0}, {-10, 3, -19, -1, 9, 18, -1, -19, -4, 0, 0, 0}, {8, 3, -20, -3, 24, 0, 1, -17, 1, 0, 0, 0}, {10, 25, 11, -15, 3, -24, -5, -9, 15, 0, 0, 0}, {-9, -10, 1, -36, -3, 13, -22, 0, 49, 0, 0, 0}, {1, -1, -12, 17, 11, -1, 3, -28, 3, 0, 0, 0}, {13, -14, 13, -13, -21, -24, 2, 6, 14, 0, 0, 0}, {-30, 3, -2, 6, -3, 13, -14, 7, -23, 0, 0, 0}, {12, -4, 2, -22, 15, -18, -3, 28, 18, 0, 0, 0}, {-28, -6, -16, 5, 4, 10, -5, 4, -5, 0, 0, 0}, {14, -10, 7, -8, 8, -4, -13, -11, -9, 0, 0, 0}, {-2, 6, -3, 4, 2, -16, 11, 0, 8, 0, 0, 0}, {11, 0, -12, -13, 14, -5, 13, 9, -4, 0, 0, 0}, {15, 23, -26, 3, 35, -54, 7, -2, 9, 0, 0, 0}, {-18, 9, -15, 15, 3, -2, 14, -1, -2, 0, 0, 0}, {10, -14, 9, -35, -5, -1, -6, 16, -21, 0, 0, 0}, {11, -2, 10, 0, -9, -9, -2, -3, 9, 0, 0, 0}, {1, -54, 1, 12, 7, 4, -24, -23, 8, 0, 0, 0}, {3, 7, 2, -1, 51, -17, -53, -7, -49, 0, 0, 0}, {-10, -9, 11, 7, -43, 6, 1, -2, 4, 0, 0, 0}, {8, 21, -33, -6, 3, -2, -1, 1, 3, 0, 0, 0}, {15, 4, 5, 0, 6, -4, -13, -13, -22, 0, 0, 0}, {-62, -15, -14, 2, 47, -8, -8, 1, 10, 0, 0, 0}, {2, 0, -31, -10, 14, -1, 4, 6, 9, 0, 0, 0}, {-22, -11, 14, -1, 25, -10, 0, 1, 0, 0, 0, 0}, {-14, -9, -1, 1, -1, 7, 0, 20, 0, 0, 0, 0}};
static const int32_t k1_nB1[12] __attribute__((aligned(16))) = {-747, 1079, 273, 51, -1, -21, 27, 422, -916, 0, 0, 0};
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
    int16_t h1[64] __attribute__((aligned(16)));   /* katman 0: 6 -> 64 */
    for (int og = 0; og < 4; og++) {   /* 4 blok = 16 cikis ayni anda: bagimsiz biriktericiler */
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
            a0 = vshlq_n_s32(a0, 1);
            a0 = vaddq_s32(a0, vld1q_s32(&k1_nB0[(16 * og + 0)]));
            a0 = vmaxq_s32(a0, vdupq_n_s32(0));
            a0 = vrshrq_n_s32(a0, 6);   /* (s + 2^5) >> 6, AP_RND */
            a0 = vminq_s32(a0, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 0), vmovn_s32(a0));
            a1 = vshlq_n_s32(a1, 1);
            a1 = vaddq_s32(a1, vld1q_s32(&k1_nB0[(16 * og + 4)]));
            a1 = vmaxq_s32(a1, vdupq_n_s32(0));
            a1 = vrshrq_n_s32(a1, 6);   /* (s + 2^5) >> 6, AP_RND */
            a1 = vminq_s32(a1, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 4), vmovn_s32(a1));
            a2 = vshlq_n_s32(a2, 1);
            a2 = vaddq_s32(a2, vld1q_s32(&k1_nB0[(16 * og + 8)]));
            a2 = vmaxq_s32(a2, vdupq_n_s32(0));
            a2 = vrshrq_n_s32(a2, 6);   /* (s + 2^5) >> 6, AP_RND */
            a2 = vminq_s32(a2, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 8), vmovn_s32(a2));
            a3 = vshlq_n_s32(a3, 1);
            a3 = vaddq_s32(a3, vld1q_s32(&k1_nB0[(16 * og + 12)]));
            a3 = vmaxq_s32(a3, vdupq_n_s32(0));
            a3 = vrshrq_n_s32(a3, 6);   /* (s + 2^5) >> 6, AP_RND */
            a3 = vminq_s32(a3, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 12), vmovn_s32(a3));
    }
    int32_t h2[12] __attribute__((aligned(16)));   /* katman 1: 64 -> 9 */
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
            a0 = vaddq_s32(a0, vld1q_s32(&k1_nB1[(0 + 0)]));
            vst1q_s32(h2 + (0 + 0), a0);
            a1 = vshlq_n_s32(a1, 2);
            a1 = vaddq_s32(a1, vld1q_s32(&k1_nB1[(0 + 4)]));
            vst1q_s32(h2 + (0 + 4), a1);
            a2 = vshlq_n_s32(a2, 2);
            a2 = vaddq_s32(a2, vld1q_s32(&k1_nB1[(0 + 8)]));
            vst1q_s32(h2 + (0 + 8), a2);
    }
    int best = 0;
    for (int k = 1; k < 9; k++) if (h2[k] > h2[best]) best = k;   /* esitlikte en kucuk */
    return best;
}
