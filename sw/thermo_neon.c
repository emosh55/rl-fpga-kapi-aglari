/* NEON termometresi (aciklama sw/thermo_neon.h'de). Bu dosya NEON ile derlenir; geri kalan program vfpv3 kalir. */
#pragma GCC target("fpu=neon")
#include <arm_neon.h>
#include <string.h>
#include "thermo_neon.h"
#ifndef __ARM_NEON
#error "NEON acilamadi: #pragma GCC target(\"fpu=neon\") bu derleyicide calismadi"
#endif

/* 4 float -> 4 sirali anahtar (thermo_key ile ayni: -0 -> +0, negatifte tum bitler ters, pozitifte isaret biti 1) */
static inline uint32x4_t key4(uint32x4_t b)
{
    const uint32x4_t s31 = vdupq_n_u32(0x80000000u);
    b = vbicq_u32(b, vceqq_u32(b, s31));                                      /* -0.0 -> +0.0 */
    uint32x4_t neg = vreinterpretq_u32_s32(vshrq_n_s32(vreinterpretq_s32_u32(b), 31));
    return veorq_u32(b, vorrq_u32(neg, s31));
}

/* c (0..16) -> 16 bitlik maske, cift serit alt 16, tek serit ust 16 bit; iki kelime = (serit0|serit1, serit2|serit3) */
static inline uint32x2_t words2(uint32x4_t c)
{
    const int32x4_t sh = {0, 16, 0, 16};
    uint32x4_t m = vsubq_u32(vshlq_u32(vdupq_n_u32(1u), vreinterpretq_s32_u32(c)), vdupq_n_u32(1u));
    m = vshlq_u32(m, sh);
    return vpadd_u32(vget_low_u32(m), vget_high_u32(m));
}

void thermo_encode_neon(const float *x, int dim, const uint32_t kt[THERMO_NEON_MAXV][16][4], uint32_t *words)
{
    uint32_t xb[8] = {0, 0, 0, 0, 0, 0, 0, 0};   /* bos seritler +0.0 (anahtari 0x80000000 < 0xFFFFFFFF) */
    memcpy(xb, x, 4u * (unsigned)dim);
    uint32x4_t k0 = key4(vld1q_u32(xb)), c0 = vdupq_n_u32(0);
    if (dim <= 4) {
#pragma GCC unroll 16
        for (int j = 0; j < 16; j++) c0 = vsubq_u32(c0, vcgtq_u32(k0, vld1q_u32(kt[0][j])));
        uint32x2_t w = words2(c0);
        vst1_lane_u32(words, w, 0);
        if (dim == 4) vst1_lane_u32(words + 1, w, 1);
        return;
    }
    uint32x4_t k1 = key4(vld1q_u32(xb + 4)), c1 = vdupq_n_u32(0);
#pragma GCC unroll 16
    for (int j = 0; j < 16; j++) {   /* iki vektor ic ice: bagimsiz zincirler, boru hatti dolu kalir */
        c0 = vsubq_u32(c0, vcgtq_u32(k0, vld1q_u32(kt[0][j])));
        c1 = vsubq_u32(c1, vcgtq_u32(k1, vld1q_u32(kt[1][j])));
    }
    vst1_u32(words, words2(c0));
    uint32x2_t w1 = words2(c1);
    vst1_lane_u32(words + 2, w1, 0);
    if (dim == 8) vst1_lane_u32(words + 3, w1, 1);
}
