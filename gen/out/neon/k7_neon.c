/* Otomatik uretildi: gen/gen_klasik_neon.py. Acrobot-v1 K-lin_b0_s0 (float32). */
#pragma GCC target("fpu=neon")
#include <arm_neon.h>
#include <stdint.h>
#ifndef __ARM_NEON
#error "NEON acilamadi: #pragma GCC target(\"fpu=neon\") bu derleyicide calismadi"
#endif
#include "k7_neon.h"
static const float k7_nmu[6] = {0.5977615118026733f, 0.002149690641090274f, 0.20145685970783234f, -0.0054397559724748135f, 0.039861708879470825f, 0.10037637501955032f};
static const float k7_nsd[6] = {0.44338303804397583f, 0.6678998470306396f, 0.7047998905181885f, 0.6801698803901672f, 2.3165502548217773f, 3.4605467319488525f};
static const float k7_nW0[8][4] __attribute__((aligned(16))) = {{0.28458288311958313f, -0.1524057388305664f, -0.36799418926239014f, 0.0f}, {-3.7573649883270264f, 0.07049749791622162f, 3.600562572479248f, 0.0f}, {0.04592059552669525f, 0.07839400321245193f, 0.24220342934131622f, 0.0f}, {-0.2069389820098877f, 0.33986181020736694f, 0.16310341656208038f, 0.0f}, {1.1880531311035156f, -2.6530206203460693f, -0.919890284538269f, 0.0f}, {-7.300315856933594f, -2.0298068523406982f, 7.20131254196167f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}};
static const float k7_nB0[4] __attribute__((aligned(16))) = {1.3785008192062378f, -2.5745418071746826f, 2.0770275592803955f, 0.0f};
int k7_policy_neon(const float *x)
{
    float h0[8] __attribute__((aligned(16)));
    for (int i = 0; i < 6; i++) h0[i] = (x[i] - k7_nmu[i]) / k7_nsd[i];   /* skaler VFP */
    h0[6] = 0.0f;
    h0[7] = 0.0f;
    float h1[4] __attribute__((aligned(16)));   /* katman 0: 6 -> 3 */
    {
            const float *w = &k7_nW0[0][0];
            float32x4_t a0 = vdupq_n_f32(0.0f);
            const float32x2_t g0 = vld1_f32(h0 + 0);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 0), g0, 0);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 4), g0, 1);
            const float32x2_t g1 = vld1_f32(h0 + 2);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 8), g1, 0);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 12), g1, 1);
            const float32x2_t g2 = vld1_f32(h0 + 4);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 16), g2, 0);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 20), g2, 1);
            a0 = vaddq_f32(a0, vld1q_f32(&k7_nB0[(0 + 0)]));
            vst1q_f32(h1 + (0 + 0), a0);
    }
    int best = 0;
    for (int k = 1; k < 3; k++) if (h1[k] > h1[best]) best = k;   /* esitlikte en kucuk */
    return best;
}
