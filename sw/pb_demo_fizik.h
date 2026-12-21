/* Pendubot yarisma benzetimi (robustness_v2; train/pendubot_saglam.py benzet), demo icin: x0 = 0, dt 0.002, 100 Hz
 * kontrol (her 5 adimda bir karar), r = 1, gurultu ve gecikme yok, 1. eklemde darbe (kirpmadan sonra eklenir).
 * Islem sirasi train/pendubot_demo.py ivme_c / benzet_iz(ters="c") ile AYNI; bilgisayarda -ffp-contract=off ile bit bit
 * ayni olmali (gen/check_pb_demo.py). Ters matris acik formulle (paketin np.linalg.inv'i yerine; FMA yok).
 * Parametre sirasi: m1 m2 l1 l2 r1 r2 I1 I2 b1 b2 cf1 cf2 g Ir gr (pb_fizik.h ile ayni enum).
 * sin/cos/atan/exp libm'den: kartta newlib, bilgisayarda glibc. Son bitte fark olabilir (kaotik sistem). */
#ifndef PB_DEMO_FIZIK_H
#define PB_DEMO_FIZIK_H
#include <math.h>
#ifndef M_PI                  /* -std=c99 gibi kati kipte math.h tanimlamayabilir; glibc ile ayni deger */
#define M_PI 3.14159265358979323846
#endif

enum { D_M1, D_M2, D_L1, D_L2, D_R1, D_R2, D_I1, D_I2, D_B1, D_B2, D_CF1, D_CF2, D_G, D_IR, D_GR };

#define PBD_DT   0.002
#define PBD_TF   10.0
#define PBD_TMAX 6.0

/* pendubot_saglam.ivme (paketin forward_dynamics'i), ters matris ivme_c gibi */
static inline void pbd_rhs(const double *p, const double x[4], double tau0, double o[4])
{
    const double q1 = x[0], q2 = x[1], v1 = x[2], v2 = x[3];
    const double m1 = p[D_M1], m2 = p[D_M2], l1 = p[D_L1], r1 = p[D_R1], r2 = p[D_R2], I1 = p[D_I1], I2 = p[D_I2];
    const double b1 = p[D_B1], b2 = p[D_B2], cf1 = p[D_CF1], cf2 = p[D_CF2], g = p[D_G], Ir = p[D_IR], gr = p[D_GR];
    const double c2 = cos(q2), s2 = sin(q2);
    const double m00 = I1 + I2 + m2 * (l1 * l1) + 2.0 * m2 * l1 * r2 * c2 + (gr * gr) * Ir + Ir;
    const double m01 = I2 + m2 * l1 * r2 * c2 - gr * Ir;
    const double m11 = I2 + (gr * gr) * Ir;
    const double C00 = -2.0 * m2 * l1 * r2 * s2 * v2;
    const double C01 = -m2 * l1 * r2 * s2 * v2;
    const double C10 = m2 * l1 * r2 * s2 * v1;
    const double s1 = sin(q1), s12 = sin(q1 + q2);
    const double G0 = -m1 * g * r1 * s1 - m2 * g * (l1 * s1 + r2 * s12);
    const double G1 = -m2 * g * r2 * s12;
    const double F0 = b1 * v1 + cf1 * atan(100.0 * v1);
    const double F1 = b2 * v2 + cf2 * atan(100.0 * v2);
    const double f0 = G0 + tau0 - (C00 * v1 + C01 * v2) - F0;
    const double f1 = G1 + 0.0 - (C10 * v1 + 0.0 * v2) - F1;
    const double r0 = 1.0 / m00;
    const double l = m01 * r0;
    const double ri = 1.0 / (m11 - l * m01);
    const double i11 = 1.0 * ri;
    const double i10 = (-l) * ri;
    const double i01 = (0.0 - m01 * i11) * r0;
    const double i00 = (1.0 - m01 * i10) * r0;
    o[0] = v1;
    o[1] = v2;
    o[2] = i00 * f0 + i01 * f1;
    o[3] = i10 * f0 + i11 * f1;
}

/* RK4, paketin sirasi: x + 0.5 dt k1, x + 0.5 dt k2, x + dt k3; x + dt ((k1 + 2 (k2 + k3) + k4) / 6) */
static inline void pbd_adim(const double *p, double x[4], double u)
{
    double k1[4], k2[4], k3[4], k4[4], t[4];
    pbd_rhs(p, x, u, k1);
    for (int i = 0; i < 4; i++) t[i] = x[i] + 0.5 * PBD_DT * k1[i];
    pbd_rhs(p, t, u, k2);
    for (int i = 0; i < 4; i++) t[i] = x[i] + 0.5 * PBD_DT * k2[i];
    pbd_rhs(p, t, u, k3);
    for (int i = 0; i < 4; i++) t[i] = x[i] + PBD_DT * k3[i];
    pbd_rhs(p, t, u, k4);
    for (int i = 0; i < 4; i++) x[i] = x[i] + PBD_DT * ((k1[i] + 2.0 * (k2[i] + k3[i]) + k4[i]) / 6.0);
}

/* gozlem (float32): cos q1, sin q1, cos q2, sin q2, q1', q2' (cos/sin double'da, sonra float) */
static inline void pbd_gozlem(const double x[4], float o[6])
{
    o[0] = (float)cos(x[0]); o[1] = (float)sin(x[0]); o[2] = (float)cos(x[1]); o[3] = (float)sin(x[1]);
    o[4] = (float)x[2]; o[5] = (float)x[3];
}

/* tek Gauss itme (train/pendubot_demo.py itme_dizisi): d[i] = A exp(-((i dt - t_p)^2) / (2 s s)) */
static inline double pbd_itme(int i, double t_p, double A, double s)
{
    const double d = (double)i * PBD_DT - t_p;
    return A * exp(-(d * d) / (2.0 * s * s));
}

/* Python'un float % 'si (isaret boleninki) */
static inline double pbd_mod(double a, double b)
{
    double m = fmod(a, b);
    if (m != 0.0) { if ((b < 0.0) != (m < 0.0)) m += b; }
    else m = copysign(0.0, b);
    return m;
}

/* pendubot_saglam.basari: |q1 mod 2pi - pi| < .35, |(q2 + pi) mod 2pi - pi| < .35, |q1'| < 1, |q2'| < 1 */
static inline int pbd_basari(const double x[4])
{
    const double y0 = pbd_mod(x[0], 2.0 * M_PI);
    const double y1 = pbd_mod(x[1] + M_PI, 2.0 * M_PI) - M_PI;
    return fabs(y0 - M_PI) < 0.35 && fabs(y1) < 0.35 && fabs(x[2]) < 1.0 && fabs(x[3]) < 1.0;
}
#endif
