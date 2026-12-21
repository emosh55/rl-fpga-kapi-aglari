/* Sayim termometresi: sw/thermo.h ile ayni bitler (sozlesme madde 1-2), K = 16 icin.
 * Bir boyuttaki 16 esik azalmayan sirada olmali (esikler yuzdelik; tekrar olabilir, ornegin 0/1 degerli boyutlarda).
 * Bu yuzden x > T[j] olan esikler bir onektir: c = gecilen esik sayisi (0..16), boyutun 16 biti = (1 << c) - 1.
 * c, tamsayi anahtarlarla (thermo_fast.h, x > t ile birebir) 5 karsilastirmalik dallanmasiz ikili aramayla bulunur.
 * Her kelime yazmacta kurulur, bellege bir kez yazilir (thermo.h'de her bit icin bellekte oku-yaz vardi).
 * -0.0 = +0.0; NaN girdi icin tanimsiz (fizikte NaN yok). -ffast-math ile derlemeyin. */
#ifndef THERMO_COUNT_H
#define THERMO_COUNT_H
#include <stdint.h>
#include "thermo_fast.h"

/* kx'ten kucuk anahtar sayisi, k[0..15] artan. */
static inline uint32_t thermo_count16(uint32_t kx, const uint32_t *k)
{
    uint32_t c = (uint32_t)(kx > k[7]) << 3;
    c += (uint32_t)(kx > k[c + 3]) << 2;
    c += (uint32_t)(kx > k[c + 1]) << 1;
    c += (uint32_t)(kx > k[c]);
    c += (uint32_t)(kx > k[c]);   /* c 15 iken 16. esik; c < 15 iken k[c] zaten gecilmemis (0 ekler) */
    return c;
}

static inline uint32_t thermo_mask16(float x, const uint32_t *k)
{
    return ((uint32_t)1u << thermo_count16(thermo_key(x), k)) - 1u;
}

/* keys: thermo_fast_keys ile bir kez hesaplanan dim*16 anahtar. words: (dim+1)/2 kelime. */
static inline void thermo_encode_count(const float *x, int dim, const uint32_t *keys, uint32_t *words)
{
    for (int w = 0; 2 * w < dim; w++) {
        uint32_t lo = thermo_mask16(x[2 * w], keys + 32 * w);
        uint32_t hi = (2 * w + 1 < dim) ? thermo_mask16(x[2 * w + 1], keys + 32 * w + 16) : 0u;
        words[w] = lo | (hi << 16);
    }
}
#endif
