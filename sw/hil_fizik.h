/* CartPole-v1 fizigi, gymnasium 1.x CartPoleEnv.step (euler) ile ayni islem sirasi, double.
 * gen/gen_hil.py bu formulun Python esini gymnasium'la her adimda bit bit karsilastirir (47682 adim, 0 fark).
 * FMA olmamali: Cortex-A9 VFPv3'te birlesik carp-topla yok; bilgisayarda -ffp-contract=off ile derleyin.
 * cos/sin libm'den gelir; kartta newlib, bilgisayarda glibc. Son bitte fark cikarsa bolum odulu farkli olabilir. */
#ifndef HIL_FIZIK_H
#define HIL_FIZIK_H
#include <math.h>

typedef struct { double x, xd, th, thd; } cp_state_t;

/* Bir adim; dusme/tasma olursa 1 dondurur (gymnasium 'terminated'). */
static inline int cp_step(cp_state_t *s, int a)
{
    const double g = 9.8, mc = 1.0, mp = 0.1, length = 0.5, fmag = 10.0, tau = 0.02;
    const double tm = mp + mc, pml = mp * length;
    const double thr = 12 * 2 * 3.141592653589793 / 360;
    double f = a == 1 ? fmag : -fmag;
    double c = cos(s->th), sn = sin(s->th);
    double temp = (f + pml * (s->thd * s->thd) * sn) / tm;
    double thacc = (g * sn - c * temp) / (length * (4.0 / 3.0 - mp * (c * c) / tm));
    double xacc = temp - pml * thacc * c / tm;
    double x = s->x + tau * s->xd, xd = s->xd + tau * xacc;
    double th = s->th + tau * s->thd, thd = s->thd + tau * thacc;
    s->x = x; s->xd = xd; s->th = th; s->thd = thd;
    return x < -2.4 || x > 2.4 || th < -thr || th > thr;
}

static inline void cp_obs(const cp_state_t *s, float *o)
{
    o[0] = (float)s->x; o[1] = (float)s->xd; o[2] = (float)s->th; o[3] = (float)s->thd;
}
#endif
