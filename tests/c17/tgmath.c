/* <tgmath.h> : la fonction suit le type de l'argument */
#include <tgmath.h>
#include <string.h>
#include "verifie.h"
#define T(x) _Generic((x), float: 1, double: 2, long double: 3, float _Complex: 4, double _Complex: 5, long double _Complex: 6, default: 0)
int main(void)
{
    float f = 0.5f; double d = 0.5; long double l = 0.5L; int i = 4;
    float _Complex cf = 0.5f; double _Complex cd = -4; long double _Complex cl = 0.5L;
    VERIFIE(T(sin(f)) == 1 && T(sin(d)) == 2 && T(sin(l)) == 3 && T(sin(i)) == 2 && T(sin(cf)) == 4 && T(sin(cd)) == 5 && T(sin(cl)) == 6);
    VERIFIE(sqrt(i) == 2 && sqrt(cd) == 2 * I && T(sqrt(l)) == 3 && sqrtl(2) == sqrt(2.0L) && sqrt(2.0L) != sqrt(2.0));
    VERIFIE(T(pow(f, f)) == 1 && T(pow(f, d)) == 2 && T(pow(f, i)) == 2 && T(pow(l, f)) == 3 && T(pow(cf, d)) == 5 && pow(i, 2) == 16);
    VERIFIE(T(fabs(cf)) == 1 && T(fabs(cd)) == 2 && fabs(cd) == 4 && fabs(-3) == 3 && T(fabs(l)) == 3);
    VERIFIE(T(exp(f)) == 1 && T(log(cl)) == 6 && T(atan2(f, l)) == 3 && T(fmax(f, f)) == 1 && fmax(i, 2.5f) == 4 && T(fma(f, f, d)) == 2);
    int e, q;
    VERIFIE(frexp(8.0f, &e) == 0.5f && e == 4 && T(frexp(l, &e)) == 3 && ldexp(f, 3) == 4 && T(ldexp(f, 3)) == 1 && scalbn(l, 2) == 2);
    VERIFIE(remquo(7.0, 2.0f, &q) == -1.0 && floor(2.5f) == 2 && ceil(l) == 1 && round(2.5) == 3 && trunc(-f) == 0 && lround(2.5L) == 3 && llrint(3.0f) == 3 && ilogb(8.0) == 3);
    VERIFIE(creal(cd) == -4 && cimag(f) == 0 && T(creal(cf)) == 1 && T(conj(d)) == 5 && carg(-1.0) > 3.14 && T(cproj(cl)) == 6);
    VERIFIE(acos(1.0) == 0 && asin(0.0f) == 0 && atan(0.0L) == 0 && acosh(1) == 0 && asinh(0) == 0 && atanh(0) == 0 && cos(0) == 1 && tan(0) == 0 && cosh(0) == 1 && sinh(0) == 0 && tanh(0) == 0);
    VERIFIE(cbrt(27) == 3 && erf(0) == 0 && erfc(0) == 1 && exp2(3) == 8 && expm1(0) == 0 && lgamma(1) == 0 && tgamma(5) == 24 && log10(100) == 2 && log1p(0) == 0 && log2(8) == 3 && logb(8) == 3);
    VERIFIE(rint(2.0) == 2 && nearbyint(2.0) == 2 && lrint(2.0) == 2 && llround(2.0) == 2 && copysign(1, -2) == -1 && fdim(3, 1) == 2 && fmin(1, 2) == 1 && fmod(7, 4) == 3 && hypot(3, 4) == 5);
    VERIFIE(nextafter(1.0f, 2) > 1 && remainder(5, 2) == 1 && scalbln(1.0, 3L) == 8 && nexttoward(1.0f, 2.0L) > 1 && T(nexttoward(f, 1)) == 1);
    return BILAN();
}
