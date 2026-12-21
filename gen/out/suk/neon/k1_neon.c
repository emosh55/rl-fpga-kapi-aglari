/* Otomatik uretildi: gen/gen_klasik_neon.py. CartPoleSwingUp-v0 K-8_b0_s0 (float32). */
#pragma GCC target("fpu=neon")
#include <arm_neon.h>
#include <stdint.h>
#ifndef __ARM_NEON
#error "NEON acilamadi: #pragma GCC target(\"fpu=neon\") bu derleyicide calismadi"
#endif
#include "k1_neon.h"
static const float k1_nmu[5] = {-1.5369237661361694f, -0.15357665717601776f, 0.7783607840538025f, 0.019063785672187805f, 0.3145129382610321f};
static const float k1_nsd[5] = {0.3331334590911865f, 0.8517786264419556f, 0.5535492300987244f, 0.29549440741539f, 1.675661563873291f};
static const float k1_nW0[8][8] __attribute__((aligned(16))) = {{0.8971723318099976f, 0.18430888652801514f, -0.3643375635147095f, -0.46686843037605286f, 1.098322868347168f, -0.27236995100975037f, -0.25720474123954773f, 1.0216708183288574f}, {0.7987722754478455f, -0.1721259206533432f, 0.10883117467164993f, 0.2926052212715149f, 2.1155762672424316f, -1.7147399187088013f, -0.4407959580421448f, -0.7846667766571045f}, {0.0688023716211319f, 1.8554737567901611f, 1.990958333015442f, 0.7019357085227966f, 1.036000370979309f, 0.009157858788967133f, 1.6967042684555054f, -0.4858604371547699f}, {-0.03833918273448944f, -0.2969636917114258f, -0.7587604522705078f, -0.7287194132804871f, 0.6464230418205261f, -1.0350819826126099f, -1.3179919719696045f, -0.016472917050123215f}, {-1.8736580610275269f, -0.33996883034706116f, -2.719749927520752f, 0.6157407760620117f, 0.15122075378894806f, 0.9029415845870972f, -0.7574797868728638f, 0.9427798390388489f}, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}};
static const float k1_nB0[8] __attribute__((aligned(16))) = {-0.6865223050117493f, -0.782282829284668f, -0.15951484441757202f, -1.7771509885787964f, 0.782648503780365f, 0.6492692828178406f, -0.2243034690618515f, 0.5764104127883911f};
static const float k1_nW1[8][4] __attribute__((aligned(16))) = {{1.0908595323562622f, -1.3126393556594849f, 0.0f, 0.0f}, {10.272913932800293f, -10.440949440002441f, 0.0f, 0.0f}, {2.7316582202911377f, -2.7723500728607178f, 0.0f, 0.0f}, {2.7921440601348877f, -2.9500112533569336f, 0.0f, 0.0f}, {-2.62341570854187f, 2.6638405323028564f, 0.0f, 0.0f}, {-1.3679455518722534f, 1.6545209884643555f, 0.0f, 0.0f}, {1.946632981300354f, -2.18170166015625f, 0.0f, 0.0f}, {0.9486679434776306f, -1.0133161544799805f, 0.0f, 0.0f}};
static const float k1_nB1[4] __attribute__((aligned(16))) = {-0.3222222626209259f, 0.5391532182693481f, 0.0f, 0.0f};
int k1_policy_neon(const float *x)
{
    float h0[8] __attribute__((aligned(16)));
    for (int i = 0; i < 5; i++) h0[i] = (x[i] - k1_nmu[i]) / k1_nsd[i];   /* skaler VFP */
    h0[5] = 0.0f;
    h0[6] = 0.0f;
    h0[7] = 0.0f;
    float h1[8] __attribute__((aligned(16)));   /* katman 0: 5 -> 8 */
    {
            const float *w = &k1_nW0[0][0];
            float32x4_t a0 = vdupq_n_f32(0.0f);
            float32x4_t a1 = vdupq_n_f32(0.0f);
            const float32x2_t g0 = vld1_f32(h0 + 0);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 0), g0, 0);
            a1 = vmlaq_lane_f32(a1, vld1q_f32(w + 4), g0, 0);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 8), g0, 1);
            a1 = vmlaq_lane_f32(a1, vld1q_f32(w + 12), g0, 1);
            const float32x2_t g1 = vld1_f32(h0 + 2);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 16), g1, 0);
            a1 = vmlaq_lane_f32(a1, vld1q_f32(w + 20), g1, 0);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 24), g1, 1);
            a1 = vmlaq_lane_f32(a1, vld1q_f32(w + 28), g1, 1);
            const float32x2_t g2 = vld1_f32(h0 + 4);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 32), g2, 0);
            a1 = vmlaq_lane_f32(a1, vld1q_f32(w + 36), g2, 0);
            a0 = vaddq_f32(a0, vld1q_f32(&k1_nB0[(0 + 0)]));
            a0 = vmaxq_f32(a0, vdupq_n_f32(0.0f));   /* -0 yerine +0: sonraki katmanda fark yok */
            vst1q_f32(h1 + (0 + 0), a0);
            a1 = vaddq_f32(a1, vld1q_f32(&k1_nB0[(0 + 4)]));
            a1 = vmaxq_f32(a1, vdupq_n_f32(0.0f));   /* -0 yerine +0: sonraki katmanda fark yok */
            vst1q_f32(h1 + (0 + 4), a1);
    }
    float h2[4] __attribute__((aligned(16)));   /* katman 1: 8 -> 2 */
    {
            const float *w = &k1_nW1[0][0];
            float32x4_t a0 = vdupq_n_f32(0.0f);
            const float32x2_t g0 = vld1_f32(h1 + 0);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 0), g0, 0);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 4), g0, 1);
            const float32x2_t g1 = vld1_f32(h1 + 2);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 8), g1, 0);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 12), g1, 1);
            const float32x2_t g2 = vld1_f32(h1 + 4);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 16), g2, 0);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 20), g2, 1);
            const float32x2_t g3 = vld1_f32(h1 + 6);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 24), g3, 0);
            a0 = vmlaq_lane_f32(a0, vld1q_f32(w + 28), g3, 1);
            a0 = vaddq_f32(a0, vld1q_f32(&k1_nB1[(0 + 0)]));
            vst1q_f32(h2 + (0 + 0), a0);
    }
    int best = 0;
    for (int k = 1; k < 2; k++) if (h2[k] > h2[best]) best = k;   /* esitlikte en kucuk */
    return best;
}
