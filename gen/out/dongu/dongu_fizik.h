/* Otomatik uretildi: gen/gen_dongu.py (commit f11ca43). Elle degistirmeyin.
 * CartPole adimi, sabit noktali Q8.24 (gen/fizik_sabit.py OPS ile bit bit ayni; PL IP'si de ayni listeden). */
#ifndef DONGU_FIZIK_H
#define DONGU_FIZIK_H
#include <stdint.h>
#define DG_MUL(a, b, f) ((int64_t)(((int64_t)(a) * (int64_t)(b) + ((int64_t)1 << ((f) - 1))) >> (f)))
#define DG_X_LIM 40265318
#define DG_TH_LIM 3513811
/* s = {x, xd, th, thd}; a = eylem (0/1). Dusme olursa 1 dondurur. */
static inline int dg_step(int32_t *s, int a)
{
    const int32_t x = s[0], xd = s[1], th = s[2], thd = s[3];
    const int32_t th2 = (int32_t)(DG_MUL(th, th, 24));
    const int32_t thd2 = (int32_t)(DG_MUL(thd, thd, 24));
    const int32_t nx = (int32_t)((int64_t)x + DG_MUL(xd, 42949673, 31));
    const int32_t nth = (int32_t)((int64_t)th + DG_MUL(thd, 42949673, 31));
    const int32_t th3 = (int32_t)(DG_MUL(th, th2, 24));
    const int32_t sp = (int32_t)((int64_t)-2796203 + DG_MUL(th2, 17895697, 31));
    const int32_t cp1 = (int32_t)((int64_t)699051 + DG_MUL(th2, -2982616, 31));
    const int32_t sn = (int32_t)((int64_t)th + DG_MUL(th3, sp, 24));
    const int32_t cp2 = (int32_t)((int64_t)-8388608 + DG_MUL(th2, cp1, 24));
    const int32_t cs = (int32_t)((int64_t)16777216 + DG_MUL(th2, cp2, 24));
    const int32_t s2 = (int32_t)(DG_MUL(sn, sn, 24));
    const int32_t gs = (int32_t)(DG_MUL(sn, 657666867, 26));
    const int32_t t1 = (int32_t)(DG_MUL(thd2, sn, 24));
    const int32_t temp = (int32_t)((int64_t)(a ? 152520145 : -152520145) + DG_MUL(t1, 97612893, 31));
    const int32_t ks = (int32_t)(DG_MUL(s2, 157132950, 31));
    const int32_t num = (int32_t)((int64_t)gs - DG_MUL(cs, temp, 24));
    const int32_t ks2 = (int32_t)(DG_MUL(ks, ks, 24));
    const int32_t omk = (int32_t)((int64_t)16777216 - ks);
    const int32_t r = (int32_t)((int64_t)omk + DG_MUL(omk, ks2, 24));
    const int32_t nR = (int32_t)(DG_MUL(num, 864231224, 29));
    const int32_t thacc = (int32_t)(DG_MUL(nR, r, 24));
    const int32_t nthd = (int32_t)((int64_t)thd + DG_MUL(thacc, 42949673, 31));
    const int32_t xdt = (int32_t)((int64_t)xd + DG_MUL(temp, 42949673, 31));
    const int32_t csk = (int32_t)(DG_MUL(cs, 1952258, 31));
    const int32_t nxd = (int32_t)((int64_t)xdt - DG_MUL(thacc, csk, 24));
    s[0] = nx; s[1] = nxd; s[2] = nth; s[3] = nthd;
    return nx > DG_X_LIM || nx < -DG_X_LIM || nth > DG_TH_LIM || nth < -DG_TH_LIM;
}
#endif
