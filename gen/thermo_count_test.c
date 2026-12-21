/* Sayim termometresi (sw/thermo_count.h) ile sozlesme termometresi (sw/thermo.h) ayni bitleri veriyor mu? Bulutta/GPU makinesinde:
 * gcc -O2 -Isw -Igen/out/m2 gen/thermo_count_test.c gen/out/m2/*.c -lm -o /tmp/tc && /tmp/tc
 * 4 M2 agi x 3 milyon gozlem: tam esik, komsu float, NaN disi her float, +-0, +-sonsuz, rastgele. Beklenen: 0 fark. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "thermo.h"
#include "thermo_count.h"
#include "m2_table.h"
static uint64_t s = 88172645463325252ull;
static uint32_t rnd(void){ s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (uint32_t)s; }
int main(void){
    long diff = 0, n = 0;
    /* 1) c sayaci: tum 17 durum, kucuk tamsayi anahtarlarla */
    uint32_t k[16]; for (int j=0;j<16;j++) k[j]=10*(j+1);
    for (uint32_t kx=0; kx<200; kx++){ uint32_t want=0; for(int j=0;j<16;j++) want += kx>k[j]; if (thermo_count16(kx,k)!=want){printf("count hata kx=%u\n",kx); diff++;} }
    for (int t=0;t<M2_N;t++){
        const m2_net_t *q=&m2_nets[t]; int D=q->D; uint32_t keys[96]; thermo_fast_keys(q->thresholds, D*16, keys);
        float x[6]; uint32_t a[3], b[3];
        for (long i=0;i<3000000;i++){
            for (int d=0; d<D; d++){
                float lo=q->thresholds[d*16], hi=q->thresholds[d*16+15], sp=hi-lo; uint32_t r=rnd();
                switch (r & 7){
                case 0: x[d]=q->thresholds[d*16+(rnd()&15)]; break;                       /* tam esik */
                case 1: x[d]=nextafterf(q->thresholds[d*16+(rnd()&15)], (rnd()&1)?INFINITY:-INFINITY); break;
                case 2: { uint32_t bits; do bits=rnd(); while(((bits>>23)&0xFF)==0xFF && (bits&0x7FFFFF)); memcpy(&x[d],&bits,4);} break; /* her float (NaN haric) */
                case 3: x[d]=(rnd()&1)?0.0f:-0.0f; break;
                case 4: x[d]=(rnd()&1)?INFINITY:-INFINITY; break;
                default: x[d]=lo-0.1f*sp+1.2f*sp*((float)(rnd()>>8)/16777216.0f);
                }
            }
            thermo_encode(x,D,16,q->thresholds,a); thermo_encode_count(x,D,keys,b);
            for (int w=0; w<(D+1)/2; w++) if (a[w]!=b[w]) { diff++; if (diff<5) printf("fark %s d=%d\n", q->net_id, D); }
            n++;
        }
    }
    printf("sayim termometresi: %ld gozlem, %ld fark\n", n, diff);
    return diff != 0;
}
