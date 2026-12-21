/* Otomatik uretildi: gen/gen_klasik_neon.py. LunarLander-v3 K-lin_b0_s0 (float32). */
#pragma GCC target("fpu=neon")
#include <arm_neon.h>
#include <stdint.h>
#ifndef __ARM_NEON
#error "NEON acilamadi: #pragma GCC target(\"fpu=neon\") bu derleyicide calismadi"
#endif
#include "k12_neon.h"
static const float k12_nmu[8] = {-0.008506808429956436f, 0.48068612813949585f, 0.006351339630782604f, -0.19086144864559174f, -0.0019885487854480743f, -0.00017070205649361014f, 0.22779999673366547f, 0.2662000060081482f};
static const float k12_nsd[8] = {0.16725733876228333f, 0.47248613834381104f, 0.18974705040454865f, 0.14059080183506012f, 0.09719007462263107f, 0.08368290215730667f, 0.41935402154922485f, 0.44201698899269104f};
static const float k12_nW0[8][4] __attribute__((aligned(16))) = {{-0.0459657683968544f, 0.8217706084251404f, -0.0788799375295639f, -0.5987706184387207f}, {0.7704660296440125f, 0.19753575325012207f, -1.2342957258224487f, 0.15461601316928864f}, {-0.07815448939800262f, 1.396955966949463f, -0.022106045857071877f, -1.0990771055221558f}, {1.9631692171096802f, 0.0757979154586792f, -2.90181040763855f, 1.1345551013946533f}, {0.12318158149719238f, -1.396515130996704f, 0.11186240613460541f, 1.2043911218643188f}, {-0.14437414705753326f, -0.7745648622512817f, 0.33323416113853455f, 0.45442330837249756f}, {0.8370363116264343f, 0.4941157102584839f, -1.2410131692886353f, -0.4810330867767334f}, {-0.5844524502754211f, -0.134020134806633f, 1.1277767419815063f, -0.14239738881587982f}};
static const float k12_nB0[4] __attribute__((aligned(16))) = {0.8979986906051636f, 0.13680484890937805f, -0.9714394807815552f, 0.2954385280609131f};
int k12_policy_neon(const float *x)
{
    float h0[8] __attribute__((aligned(16)));
    for (int i = 0; i < 8; i++) h0[i] = (x[i] - k12_nmu[i]) / k12_nsd[i];   /* skaler VFP */
    float h1[4] __attribute__((aligned(16)));   /* katman 0: 8 -> 4 */
    {
            const float *w = &k12_nW0[0][0];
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
            const float32x2_t g3 = vld1_f32(h0 + 6);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 24), g3, 0);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 28), g3, 1);
            a0 = vaddq_f32(a0, vld1q_f32(&k12_nB0[(0 + 0)]));
            vst1q_f32(h1 + (0 + 0), a0);
    }
    int best = 0;
    for (int k = 1; k < 4; k++) if (h1[k] > h1[best]) best = k;   /* esitlikte en kucuk */
    return best;
}
