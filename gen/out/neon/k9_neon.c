/* Otomatik uretildi: gen/gen_klasik_neon.py. Acrobot-v1 K-16x16_b8_s0 (bit 8). */
#pragma GCC target("fpu=neon")
#include <arm_neon.h>
#include <stdint.h>
#ifndef __ARM_NEON
#error "NEON acilamadi: #pragma GCC target(\"fpu=neon\") bu derleyicide calismadi"
#endif
#include "k9_neon.h"
static const float k9_nmu[6] = {0.5977615118026733f, 0.002149690641090274f, 0.20145685970783234f, -0.0054397559724748135f, 0.039861708879470825f, 0.10037637501955032f};
static const float k9_nsd[6] = {0.44338303804397583f, 0.6678998470306396f, 0.7047998905181885f, 0.6801698803901672f, 2.3165502548217773f, 3.4605467319488525f};
static const int16_t k9_nW0[8][16] __attribute__((aligned(16))) = {{-9, -12, -3, 20, 25, 4, -17, 37, 31, -10, 10, -17, -6, 16, 17, -10}, {-12, -29, 49, -75, 25, -39, -42, 38, 21, 9, -4, 13, 30, 30, -6, -10}, {29, 36, -10, -13, -2, -48, 20, -35, 21, 8, 33, -19, 36, 9, 15, -3}, {25, 12, 23, -9, 2, 14, 1, -15, 15, -62, -5, -1, -5, -4, 15, 12}, {-22, 38, 59, 46, -52, 21, 40, 9, 26, 19, -5, -38, -21, -30, 47, -50}, {-58, 39, 76, 65, 58, -6, -38, 39, -31, -11, 79, 55, 95, 63, -46, -72}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
static const int32_t k9_nB0[16] __attribute__((aligned(16))) = {1300, -1076, 960, 446, -84, -1116, 634, 560, 738, 1054, 626, 1388, 64, 898, 136, 616};
static const int16_t k9_nW1[16][16] __attribute__((aligned(16))) = {{-24, 33, 27, 21, 22, 14, -18, 2, 33, 20, 37, -1, 14, -23, 10, 23}, {15, -47, 46, -30, 5, 19, 17, 35, -5, -65, 11, -59, -68, -4, 28, -17}, {3, -7, -18, -107, 7, 46, 18, -10, -55, -2, -4, -50, -65, 30, 42, -63}, {13, 26, -36, 15, 2, -8, 16, 15, -2, 34, 29, 41, 27, 5, 17, 17}, {27, -22, 26, 19, -10, -4, 6, -3, -33, -7, -18, -38, 66, 27, -6, -14}, {-34, 16, 62, 30, 3, 22, -27, -11, -2, 25, -30, 38, -37, -2, 17, 24}, {-56, -16, -7, 23, 20, 16, -20, -37, 44, -15, 42, 3, -48, -24, 6, 21}, {25, 7, 6, 14, -13, -27, 21, 16, 5, 23, 20, 13, -27, 27, 47, 5}, {-6, 29, -4, -1, 15, 15, 1, 23, 9, 31, 50, 18, -25, -9, 9, 25}, {7, -5, 2, 17, 17, 5, 9, 1, 4, -10, 24, 37, 17, 32, 34, 29}, {46, -26, -104, -3, -23, 9, 33, 39, -30, -32, -9, -13, 26, 37, 33, -15}, {29, -34, -4, 8, -10, 3, 24, 34, -5, -28, -55, 4, -12, 21, -3, -10}, {26, -16, -32, -55, -7, -14, 11, 12, -42, -19, -58, -41, 13, 14, 16, -45}, {28, -34, -41, 6, -7, 2, 20, 4, -4, 1, -51, 1, 6, 26, 14, 8}, {-21, 20, 58, 8, 12, -15, -27, -44, 7, 23, 32, 20, -9, -34, 5, -12}, {1, -4, -2, 33, 2, -30, -4, 3, 14, 20, 8, -16, 63, -15, -46, 6}};
static const int32_t k9_nB1[16] __attribute__((aligned(16))) = {810, 866, -1106, 892, -180, 996, 824, 690, 1108, 648, 192, 280, -18, 1046, 338, 236};
static const int16_t k9_nW2[16][4] __attribute__((aligned(16))) = {{-39, -1, 17, 0}, {26, -21, -27, 0}, {11, 70, -53, 0}, {46, 0, -41, 0}, {8, -3, -12, 0}, {18, -47, 16, 0}, {-27, -13, 32, 0}, {-23, -17, 35, 0}, {24, -4, -21, 0}, {29, 12, -27, 0}, {44, 5, -64, 0}, {39, -28, -45, 0}, {-8, 25, -46, 0}, {-32, -19, 28, 0}, {-13, -18, 34, 0}, {23, 6, -22, 0}};
static const int32_t k9_nB2[4] __attribute__((aligned(16))) = {86, -778, 225, 0};
int k9_policy_neon(const float *x)
{
    float t[8] __attribute__((aligned(16)));
    for (int i = 0; i < 6; i++) t[i] = (x[i] - k9_nmu[i]) / k9_nsd[i];   /* skaler VFP, skaler kodla ayni */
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
            const int16_t *w = &k9_nW0[0][16 * og];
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
            a0 = vaddq_s32(a0, vld1q_s32(&k9_nB0[(16 * og + 0)]));
            a0 = vmaxq_s32(a0, vdupq_n_s32(0));
            a0 = vrshrq_n_s32(a0, 6);   /* (s + 2^5) >> 6, AP_RND */
            a0 = vminq_s32(a0, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 0), vmovn_s32(a0));
            a1 = vaddq_s32(a1, vld1q_s32(&k9_nB0[(16 * og + 4)]));
            a1 = vmaxq_s32(a1, vdupq_n_s32(0));
            a1 = vrshrq_n_s32(a1, 6);   /* (s + 2^5) >> 6, AP_RND */
            a1 = vminq_s32(a1, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 4), vmovn_s32(a1));
            a2 = vaddq_s32(a2, vld1q_s32(&k9_nB0[(16 * og + 8)]));
            a2 = vmaxq_s32(a2, vdupq_n_s32(0));
            a2 = vrshrq_n_s32(a2, 6);   /* (s + 2^5) >> 6, AP_RND */
            a2 = vminq_s32(a2, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 8), vmovn_s32(a2));
            a3 = vaddq_s32(a3, vld1q_s32(&k9_nB0[(16 * og + 12)]));
            a3 = vmaxq_s32(a3, vdupq_n_s32(0));
            a3 = vrshrq_n_s32(a3, 6);   /* (s + 2^5) >> 6, AP_RND */
            a3 = vminq_s32(a3, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 12), vmovn_s32(a3));
    }
    int16_t h2[16] __attribute__((aligned(16)));   /* katman 1: 16 -> 16 */
    for (int og = 0; og < 1; og++) {   /* 4 blok = 16 cikis ayni anda: bagimsiz biriktericiler */
            const int16_t *w = &k9_nW1[0][16 * og];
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
            a0 = vaddq_s32(a0, vld1q_s32(&k9_nB1[(16 * og + 0)]));
            a0 = vmaxq_s32(a0, vdupq_n_s32(0));
            a0 = vrshrq_n_s32(a0, 7);   /* (s + 2^6) >> 7, AP_RND */
            a0 = vminq_s32(a0, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h2 + (16 * og + 0), vmovn_s32(a0));
            a1 = vaddq_s32(a1, vld1q_s32(&k9_nB1[(16 * og + 4)]));
            a1 = vmaxq_s32(a1, vdupq_n_s32(0));
            a1 = vrshrq_n_s32(a1, 7);   /* (s + 2^6) >> 7, AP_RND */
            a1 = vminq_s32(a1, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h2 + (16 * og + 4), vmovn_s32(a1));
            a2 = vaddq_s32(a2, vld1q_s32(&k9_nB1[(16 * og + 8)]));
            a2 = vmaxq_s32(a2, vdupq_n_s32(0));
            a2 = vrshrq_n_s32(a2, 7);   /* (s + 2^6) >> 7, AP_RND */
            a2 = vminq_s32(a2, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h2 + (16 * og + 8), vmovn_s32(a2));
            a3 = vaddq_s32(a3, vld1q_s32(&k9_nB1[(16 * og + 12)]));
            a3 = vmaxq_s32(a3, vdupq_n_s32(0));
            a3 = vrshrq_n_s32(a3, 7);   /* (s + 2^6) >> 7, AP_RND */
            a3 = vminq_s32(a3, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h2 + (16 * og + 12), vmovn_s32(a3));
    }
    int32_t h3[4] __attribute__((aligned(16)));   /* katman 2: 16 -> 3 */
    {
            const int16_t *w = &k9_nW2[0][0];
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
            a0 = vaddq_s32(a0, vld1q_s32(&k9_nB2[(0 + 0)]));
            vst1q_s32(h3 + (0 + 0), a0);
    }
    int best = 0;
    for (int k = 1; k < 3; k++) if (h3[k] > h3[best]) best = k;   /* esitlikte en kucuk */
    return best;
}
