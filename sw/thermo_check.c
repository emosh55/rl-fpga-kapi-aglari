/* O2: thermo_encode'u bilgisayarda Python referansiyla karsilastirmak icin.
 * Girdi (stdin): "N D K", sonra D*K esik, sonra N*D durum (hepsi %.9g ile yazilmis float32).
 * Cikti (stdout): her durum icin bir satir, kelimeler onaltilik. */
#include <stdio.h>
#include <stdlib.h>
#include "thermo.h"

int main(void)
{
    int n, d, k;
    if (scanf("%d %d %d", &n, &d, &k) != 3) return 1;
    float *T = malloc(sizeof(float) * d * k), *x = malloc(sizeof(float) * d);
    uint32_t words[8];
    if (d * k > 256) return 2;
    for (int i = 0; i < d * k; i++)
        if (scanf("%f", &T[i]) != 1) return 3;
    for (int s = 0; s < n; s++) {
        for (int j = 0; j < d; j++)
            if (scanf("%f", &x[j]) != 1) return 4;
        thermo_encode(x, d, k, T, words);
        for (int w = 0; w < (d * k + 31) / 32; w++)
            printf(w ? " %08x" : "%08x", (unsigned)words[w]);
        printf("\n");
    }
    return 0;
}
