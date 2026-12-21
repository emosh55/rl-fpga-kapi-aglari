/* Otomatik uretildi: gen/gen_klasik_neon.py. Acrobot-v1 K-16_b8_s0 (bit 8). */
#pragma GCC target("fpu=neon")
#include <arm_neon.h>
#include <stdint.h>
#ifndef __ARM_NEON
#error "NEON acilamadi: #pragma GCC target(\"fpu=neon\") bu derleyicide calismadi"
#endif
#include "k8_neon.h"
static const float k8_nmu[6] = {0.5977615118026733f, 0.002149690641090274f, 0.20145685970783234f, -0.0054397559724748135f, 0.039861708879470825f, 0.10037637501955032f};
static const float k8_nsd[6] = {0.44338303804397583f, 0.6678998470306396f, 0.7047998905181885f, 0.6801698803901672f, 2.3165502548217773f, 3.4605467319488525f};
static const int16_t k8_nW0[8][16] __attribute__((aligned(16))) = {{-13, 11, 12, 14, -14, -15, -5, -2, -6, -17, 23, -6, -10, 23, 34, 4}, {-19, 5, 37, -55, 36, 14, 18, 32, 32, -8, 17, 9, 21, 2, 4, -47}, {18, 34, -18, 0, 0, -2, 12, -14, 1, 41, 11, -17, 37, 24, 15, 0}, {-1, -13, 12, -11, 17, 22, -3, -16, 19, -3, 34, 1, 4, -23, 1, -11}, {-16, -2, 48, 42, -43, 50, -3, -51, 33, -1, 47, -33, 2, -37, 44, -36}, {21, 89, 59, 6, 29, 59, 24, -13, 40, -40, -47, 45, 88, 60, -40, -88}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
static const int32_t k8_nB0[16] __attribute__((aligned(16))) = {759, 172, 637, -92, -2, 83, 1820, 683, 515, 535, 293, 1127, 400, 1244, 485, 986};
static const int16_t k8_nW1[16][4] __attribute__((aligned(16))) = {{-12, 4, 25, 0}, {-46, -2, 35, 0}, {-50, -9, 26, 0}, {28, -12, -34, 0}, {19, 31, -31, 0}, {25, -4, -12, 0}, {14, -36, -4, 0}, {-28, 2, 23, 0}, {-23, -4, 30, 0}, {15, -1, -30, 0}, {23, 1, -45, 0}, {-18, -13, 26, 0}, {-44, 0, 19, 0}, {-35, 0, 23, 0}, {28, -15, -25, 0}, {35, 8, -67, 0}};
static const int32_t k8_nB1[4] __attribute__((aligned(16))) = {732, -1797, -85, 0};
int k8_policy_neon(const float *x)
{
    float t[8] __attribute__((aligned(16)));
    for (int i = 0; i < 6; i++) t[i] = (x[i] - k8_nmu[i]) / k8_nsd[i];   /* skaler VFP, skaler kodla ayni */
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
            const int16_t *w = &k8_nW0[0][16 * og];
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
            a0 = vaddq_s32(a0, vld1q_s32(&k8_nB0[(16 * og + 0)]));
            a0 = vmaxq_s32(a0, vdupq_n_s32(0));
            a0 = vrshrq_n_s32(a0, 6);   /* (s + 2^5) >> 6, AP_RND */
            a0 = vminq_s32(a0, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 0), vmovn_s32(a0));
            a1 = vaddq_s32(a1, vld1q_s32(&k8_nB0[(16 * og + 4)]));
            a1 = vmaxq_s32(a1, vdupq_n_s32(0));
            a1 = vrshrq_n_s32(a1, 6);   /* (s + 2^5) >> 6, AP_RND */
            a1 = vminq_s32(a1, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 4), vmovn_s32(a1));
            a2 = vaddq_s32(a2, vld1q_s32(&k8_nB0[(16 * og + 8)]));
            a2 = vmaxq_s32(a2, vdupq_n_s32(0));
            a2 = vrshrq_n_s32(a2, 6);   /* (s + 2^5) >> 6, AP_RND */
            a2 = vminq_s32(a2, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 8), vmovn_s32(a2));
            a3 = vaddq_s32(a3, vld1q_s32(&k8_nB0[(16 * og + 12)]));
            a3 = vmaxq_s32(a3, vdupq_n_s32(0));
            a3 = vrshrq_n_s32(a3, 6);   /* (s + 2^5) >> 6, AP_RND */
            a3 = vminq_s32(a3, vdupq_n_s32(255));   /* AP_SAT */
            vst1_s16(h1 + (16 * og + 12), vmovn_s32(a3));
    }
    int32_t h2[4] __attribute__((aligned(16)));   /* katman 1: 16 -> 3 */
    {
            const int16_t *w = &k8_nW1[0][0];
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
            a0 = vshlq_n_s32(a0, 1);
            a0 = vaddq_s32(a0, vld1q_s32(&k8_nB1[(0 + 0)]));
            vst1q_s32(h2 + (0 + 0), a0);
    }
    int best = 0;
    for (int k = 1; k < 3; k++) if (h2[k] > h2[best]) best = k;   /* esitlikte en kucuk */
    return best;
}
