/* Termometre kodlamasi (arayuz sozlesmesi v1, madde 1-3).
 * Gozlem once float32'ye cevrilir, sonra float32 esikle x > t karsilastirilir.
 * Bit sirasi: once boyut, sonra kucukten buyuge esik; i. bit, i/32. kelimenin i%32. bitidir.
 * -ffast-math ile derlenmemeli. */
#ifndef THERMO_H
#define THERMO_H
#include <stdint.h>

static inline void thermo_encode(const float *x, int dim, int k, const float *T, uint32_t *words)
{
    int nbits = dim * k;
    for (int w = 0; w < (nbits + 31) / 32; w++)
        words[w] = 0;
    for (int d = 0; d < dim; d++)
        for (int j = 0; j < k; j++) {
            int i = d * k + j;
            if (x[d] > T[i])
                words[i / 32] |= (uint32_t)1u << (i % 32);
        }
}
#endif
