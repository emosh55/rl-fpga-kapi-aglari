/* Hizli termometre: sw/thermo.h ile ayni bitler (sozlesme madde 1-2), float karsilastirma yerine tamsayi.
 * float32 bitleri sirali tamsayiya cevrilir: negatifte tum bitler ters, pozitifte isaret biti 1.
 * -0.0, +0.0'a esitlenir (float'ta -0 == +0). NaN girdi icin tanimsiz (fizikte NaN yok).
 * Esikler bir kez thermo_fast_keys ile anahtara cevrilir. Esitlik 0 verir (x > t). */
#ifndef THERMO_FAST_H
#define THERMO_FAST_H
#include <stdint.h>
#include <string.h>

static inline uint32_t thermo_key(float f)
{
    uint32_t b;
    memcpy(&b, &f, 4);
    if (b == 0x80000000u) b = 0;
    return (b & 0x80000000u) ? ~b : (b | 0x80000000u);
}

static inline void thermo_fast_keys(const float *T, int n, uint32_t *keys)
{
    for (int i = 0; i < n; i++) keys[i] = thermo_key(T[i]);
}

static inline void thermo_encode_fast(const float *x, int dim, int k, const uint32_t *keys, uint32_t *words)
{
    int nbits = dim * k;
    for (int w = 0; w < (nbits + 31) / 32; w++)
        words[w] = 0;
    for (int d = 0; d < dim; d++) {
        uint32_t kx = thermo_key(x[d]);
        for (int j = 0; j < k; j++) {
            int i = d * k + j;
            words[i / 32] |= (uint32_t)(kx > keys[i]) << (i % 32);
        }
    }
}
#endif
