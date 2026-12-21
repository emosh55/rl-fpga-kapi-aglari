/* Otomatik uretildi: gen/gen_klasik_neon.py. LunarLander-v3 K-32_b8_s0 (bit 8). */
#pragma GCC target("fpu=neon")
#include <arm_neon.h>
#include <stdint.h>
#ifndef __ARM_NEON
#error "NEON acilamadi: #pragma GCC target(\"fpu=neon\") bu derleyicide calismadi"
#endif
#include "k13_neon.h"
static const float k13_nmu[8] = {-0.008506808429956436f, 0.48068612813949585f, 0.006351339630782604f, -0.19086144864559174f, -0.0019885487854480743f, -0.00017070205649361014f, 0.22779999673366547f, 0.2662000060081482f};
static const float k13_nsd[8] = {0.16725733876228333f, 0.47248613834381104f, 0.18974705040454865f, 0.14059080183506012f, 0.09719007462263107f, 0.08368290215730667f, 0.41935402154922485f, 0.44201698899269104f};
static const int16_t k13_nW0[8][32] __attribute__((aligned(16))) = {{-13, 4, -11, -11, -14, 27, 2, 16, 6, -12, 0, 3, -4, 13, -22, -3, -17, -9, -11, -9, 13, 6, 12, 23, -31, 4, 17, -19, -21, 10, 2, -3}, {-17, 11, 16, -4, -34, 2, 4, 14, 8, 14, -4, 3, -49, -15, 41, -25, 6, 26, -16, -19, 19, 13, 11, 18, -7, -4, 5, -14, -1, -31, -21, 16}, {-23, 8, -13, -20, -13, 29, 15, 24, 11, -25, -7, -2, -6, 21, -25, -15, -33, -18, -30, -10, 10, 11, 23, 43, -45, 29, 33, -35, -35, 18, 7, -4}, {-3, 35, 54, -17, -56, -40, 15, 1, -2, 13, 2, 35, 43, -50, 43, -27, 19, 56, -19, -66, 38, 29, 33, 14, 10, -56, 4, -48, -27, -17, -80, 16}, {11, -8, 20, 24, 9, -44, -14, -32, -13, 27, 6, 12, 9, -21, 18, 13, 38, 22, 20, 22, -21, -13, -24, -44, 39, -27, -31, 35, 31, -15, -6, 11}, {-1, -8, -2, -6, 8, -17, 10, -2, -7, 11, 27, -2, 1, -6, -1, 15, 22, 6, 23, 19, -2, -9, -12, -37, 12, -7, -17, 15, 26, -7, -2, -9}, {23, 33, -6, -31, -43, -5, 5, 12, -8, 9, -2, -19, 32, 0, -18, -45, -12, 11, -19, -22, 10, 32, 43, 7, -33, -33, 45, -16, -18, 19, 7, -28}, {19, -20, 9, -2, 24, 9, 0, -6, -25, 13, -11, 15, -14, 35, -51, 1, -18, -50, 33, 35, -10, -7, -8, -9, 5, 23, 0, 28, -30, 19, 24, 5}};
static const int32_t k13_nB0[32] __attribute__((aligned(16))) = {-884, 944, 84, 378, 276, 1302, -798, 580, -448, 1326, -2586, -1070, -1394, 438, 784, 356, 456, 1232, 972, 310, 1538, 498, 512, 1196, 1456, 364, 364, 490, -234, -1228, 400, 476};
static const int16_t k13_nW1[32][4] __attribute__((aligned(16))) = {{9, -12, 2, 16}, {2, -1, -16, -3}, {23, 1, -46, 17}, {0, 2, 5, 19}, {-14, -13, 21, -1}, {-23, 10, 4, -31}, {-2, 4, -14, 1}, {1, 3, -8, -17}, {-1, -3, -1, -5}, {12, -20, -7, 12}, {-25, -81, 37, 22}, {-12, -6, 1, 11}, {16, -29, -41, 4}, {-26, -4, 7, -19}, {25, -6, -20, 7}, {-17, -5, 7, 8}, {6, -11, 5, 18}, {18, 1, -26, 22}, {-8, -15, 7, 10}, {-15, -21, 19, -9}, {11, 7, -23, 1}, {13, 6, -22, -1}, {15, 10, -42, -9}, {-9, 18, -15, -25}, {7, -16, 8, 24}, {-24, 12, 13, -23}, {8, 18, -10, -27}, {-11, -11, 18, 8}, {-10, -11, 23, 15}, {-5, 17, -10, 16}, {-22, -3, 16, -28}, {-2, -1, -10, 5}};
static const int32_t k13_nB1[4] __attribute__((aligned(16))) = {656, 212, -1030, -590};
int k13_policy_neon(const float *x)
{
    float t[8] __attribute__((aligned(16)));
    for (int i = 0; i < 8; i++) t[i] = (x[i] - k13_nmu[i]) / k13_nsd[i];   /* skaler VFP, skaler kodla ayni */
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
    int16_t h1[32] __attribute__((aligned(16)));   /* katman 0: 8 -> 32 */
    for (int og = 0; og < 2; og++) {   /* 4 blok = 16 cikis ayni anda: bagimsiz biriktericiler */
            const int16_t *w = &k13_nW0[0][16 * og];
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
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 192), g1, 2);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 196), g1, 2);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 200), g1, 2);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 204), g1, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 224), g1, 3);
            a1 = vmlal_lane_s16(a1, vld1_s16(w + 228), g1, 3);
            a2 = vmlal_lane_s16(a2, vld1_s16(w + 232), g1, 3);
            a3 = vmlal_lane_s16(a3, vld1_s16(w + 236), g1, 3);
            a0 = vaddq_s32(a0, vld1q_s32(&k13_nB0[(16 * og + 0)]));
            a0 = vmaxq_s32(a0, vdupq_n_s32(0));
            a0 = vrshrq_n_s32(a0, 6);   /* (s + 2^5) >> 6, AP_RND */
            a0 = vminq_s32(a0, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 0), vmovn_s32(a0));
            a1 = vaddq_s32(a1, vld1q_s32(&k13_nB0[(16 * og + 4)]));
            a1 = vmaxq_s32(a1, vdupq_n_s32(0));
            a1 = vrshrq_n_s32(a1, 6);   /* (s + 2^5) >> 6, AP_RND */
            a1 = vminq_s32(a1, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 4), vmovn_s32(a1));
            a2 = vaddq_s32(a2, vld1q_s32(&k13_nB0[(16 * og + 8)]));
            a2 = vmaxq_s32(a2, vdupq_n_s32(0));
            a2 = vrshrq_n_s32(a2, 6);   /* (s + 2^5) >> 6, AP_RND */
            a2 = vminq_s32(a2, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 8), vmovn_s32(a2));
            a3 = vaddq_s32(a3, vld1q_s32(&k13_nB0[(16 * og + 12)]));
            a3 = vmaxq_s32(a3, vdupq_n_s32(0));
            a3 = vrshrq_n_s32(a3, 6);   /* (s + 2^5) >> 6, AP_RND */
            a3 = vminq_s32(a3, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 12), vmovn_s32(a3));
    }
    int32_t h2[4] __attribute__((aligned(16)));   /* katman 1: 32 -> 4 */
    {
            const int16_t *w = &k13_nW1[0][0];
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
            const int16x4_t g4 = vld1_s16(h1 + 16);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 64), g4, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 68), g4, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 72), g4, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 76), g4, 3);
            const int16x4_t g5 = vld1_s16(h1 + 20);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 80), g5, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 84), g5, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 88), g5, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 92), g5, 3);
            const int16x4_t g6 = vld1_s16(h1 + 24);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 96), g6, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 100), g6, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 104), g6, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 108), g6, 3);
            const int16x4_t g7 = vld1_s16(h1 + 28);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 112), g7, 0);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 116), g7, 1);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 120), g7, 2);
            a0 = vmlal_lane_s16(a0, vld1_s16(w + 124), g7, 3);
            a0 = vaddq_s32(a0, vld1q_s32(&k13_nB1[(0 + 0)]));
            vst1q_s32(h2 + (0 + 0), a0);
    }
    int best = 0;
    for (int k = 1; k < 4; k++) if (h2[k] > h2[best]) best = k;   /* esitlikte en kucuk */
    return best;
}
