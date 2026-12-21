/* Pendubot fizigi (6 Nm, yalnizca omuz motoru), train/pendubot.py ile AYNI islem sirasi (double, RK4, dt 0.01).
 * Parametre sirasi pb_par[]: m1 m2 l1 l2 r1 r2 I1 I2 b1 b2 cf1 cf2 g Ir gr (gen/gen_pb_kart.py, data/pendubot_param.json).
 * Birlesik carpma-toplama yok: Cortex-A9 VFPv3'te FMA komutu yok; bilgisayarda -ffp-contract=off ile derleyin.
 * sin/cos/atan libm'den: kartta newlib, bilgisayarda glibc (Python da glibc). Son bitte fark olabilir. */
#ifndef PB_FIZIK_H
#define PB_FIZIK_H
#include <math.h>

enum { P_M1, P_M2, P_L1, P_L2, P_R1, P_R2, P_I1, P_I2, P_B1, P_B2, P_CF1, P_CF2, P_G, P_IR, P_GR };

static inline void pb_rhs(const double *p, const double s[4], double u, double o[4])
{
    const double q1 = s[0], q2 = s[1], d1 = s[2], d2 = s[3];
    const double s1 = sin(q1), s2 = sin(q2), c2 = cos(q2), s12 = sin(q1 + q2);
    const double m2 = p[P_M2], l1 = p[P_L1], r2 = p[P_R2];
    const double k = l1 * m2 * r2;
    const double M11 = p[P_I1] + p[P_I2] + l1 * l1 * m2 + 2.0 * k * c2 + p[P_GR] * p[P_GR] * p[P_IR] + p[P_IR];
    const double M12 = p[P_I2] + k * c2 - p[P_GR] * p[P_IR];
    const double M22 = p[P_I2] + p[P_GR] * p[P_GR] * p[P_IR];
    const double Cq1 = -2.0 * d2 * k * s2 * d1 - d2 * k * s2 * d2;
    const double Cq2 = d1 * k * s2 * d1;
    const double G1 = -p[P_G] * p[P_M1] * p[P_R1] * s1 - p[P_G] * m2 * (l1 * s1 + r2 * s12);
    const double G2 = -p[P_G] * m2 * r2 * s12;
    const double F1 = p[P_B1] * d1 + p[P_CF1] * atan(100.0 * d1);
    const double F2 = p[P_B2] * d2 + p[P_CF2] * atan(100.0 * d2);
    const double b1 = u - Cq1 + G1 - F1, b2 = -Cq2 + G2 - F2;
    const double det = M11 * M22 - M12 * M12;
    o[0] = d1;
    o[1] = d2;
    o[2] = (M22 * b1 - M12 * b2) / det;
    o[3] = (M11 * b2 - M12 * b1) / det;
}

/* s <- RK4 adimi (train/pendubot.py step_state: x + 0.5 * dt * k, x + dt / 6 * (a + 2 b + 2 c + d)) */
static inline void pb_adim(const double *p, double s[4], double u, double dt)
{
    double k1[4], k2[4], k3[4], k4[4], t[4];
    pb_rhs(p, s, u, k1);
    for (int i = 0; i < 4; i++) t[i] = s[i] + 0.5 * dt * k1[i];
    pb_rhs(p, t, u, k2);
    for (int i = 0; i < 4; i++) t[i] = s[i] + 0.5 * dt * k2[i];
    pb_rhs(p, t, u, k3);
    for (int i = 0; i < 4; i++) t[i] = s[i] + dt * k3[i];
    pb_rhs(p, t, u, k4);
    for (int i = 0; i < 4; i++) s[i] = s[i] + dt / 6.0 * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
}

/* gozlem (float32): cos q1, sin q1, cos q2, sin q2, q1', q2' */
static inline void pb_gozlem(const double s[4], float x[6])
{
    x[0] = (float)cos(s[0]); x[1] = (float)sin(s[0]); x[2] = (float)cos(s[1]); x[3] = (float)sin(s[1]);
    x[4] = (float)s[2]; x[5] = (float)s[3];
}

/* odul u1 u2 / (1 + c v^2) ve uc nokta yuksekligi (train/pendubot.py odul, yukseklik) */
static inline double pb_odul(const double s[4], double hc)
{
    return (1.0 - cos(s[0])) / 2.0 * (1.0 - cos(s[0] + s[1])) / 2.0 / (1.0 + hc * (s[2] * s[2] + s[3] * s[3]));
}
static inline double pb_yukseklik(const double *p, const double s[4])
{
    return -p[P_L1] * cos(s[0]) - p[P_L2] * cos(s[0] + s[1]);
}
#endif
