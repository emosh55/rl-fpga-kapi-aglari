/* NEON termometresi: sw/thermo.h ile ayni bitler (sozlesme madde 1-2), K = 16, cift D <= 8 (CartPole 4, Acrobot 6,
 * LunarLander 8). Karsilastirma thermo_fast.h'deki tamsayi anahtarlarla yapilir (x > t ile birebir; NEON'un float
 * karsilastirmasi denormallari sifira yuvarladigi icin float karsilastirma KULLANILMAZ).
 * Yerlesim: her NEON seridi bir boyut. 4 boyut ayni anda 16 esikle karsilastirilir; c = gecilen esik sayisi,
 * boyutun 16 biti = (1 << c) - 1, iki boyut bir kelimede (cift boyut alt 16, tek boyut ust 16 bit).
 * Esikler bir kez thermo_neon_keys ile [vektor][esik][serit] duzenine cevrilir; bos seritlere 0xFFFFFFFF yazilir
 * (hicbir anahtar bundan buyuk degildir, maske 0 olur). -0.0 = +0.0; NaN girdi icin tanimsiz (fizikte NaN yok).
 * Bu dosyayi iceren .c dosyasi NEON ile derlenmelidir (#pragma GCC target("fpu=neon"), arm_neon.h'den once). */
#ifndef THERMO_NEON_H
#define THERMO_NEON_H
#include <stdint.h>
#include "thermo_fast.h"

#define THERMO_NEON_MAXV 2   /* en cok 2 vektor = 8 boyut */

/* T: dim*16 esik (sozlesme sirasi). kt: [THERMO_NEON_MAXV][16][4] anahtar. Donus: 0 tamam, -1 desteklenmeyen dim. */
static inline int thermo_neon_keys(const float *T, int dim, uint32_t kt[THERMO_NEON_MAXV][16][4])
{
    if (dim < 2 || dim > 4 * THERMO_NEON_MAXV || (dim & 1)) return -1;
    for (int v = 0; v < THERMO_NEON_MAXV; v++)
        for (int j = 0; j < 16; j++)
            for (int l = 0; l < 4; l++) {
                int d = 4 * v + l;
                kt[v][j][l] = d < dim ? thermo_key(T[16 * d + j]) : 0xFFFFFFFFu;
            }
    return 0;
}

void thermo_encode_neon(const float *x, int dim, const uint32_t kt[THERMO_NEON_MAXV][16][4], uint32_t *words);
#endif
