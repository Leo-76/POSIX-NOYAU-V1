/* _Complex et <complex.h> */
#include <complex.h>
#include <stdarg.h>
#include <string.h>
#include "verifie.h"
static double complex global = 1.0 + 2.0 * I;
static float complex petit = 3.0f * I;
static long double complex grand = CMPLXL(1.5L, -2);
static double complex table[2] = { 4, (1 + 2 * I) * (3 - I) };
struct s { char c; double complex z; };
static double complex carre(double complex z) { return z * z; }
static float complex moitie(float complex z) { return z / 2; }
static long double complex inverse(long double complex z) { return 1 / z; }
static double complex cinq(int a, float complex b, double c, long double complex d, double complex e) { return a + b + c + (double complex)d + e; }
static double complex somme(int n, ...)
{
    va_list a; va_start(a, n);
    double complex s = 0;
    for (int i = 0; i < n; i++) { s += va_arg(a, double complex); s += (double complex)va_arg(a, long double complex); }
    va_end(a);
    return s;
}
int main(void)
{
    VERIFIE(sizeof(float complex) == 8 && sizeof(double complex) == 16 && sizeof(long double complex) == 32);
    VERIFIE(creal(global) == 1 && cimag(global) == 2 && crealf(petit) == 0 && cimagf(petit) == 3);
    VERIFIE(creall(grand) == 1.5L && cimagl(grand) == -2);
    VERIFIE(table[0] == 4 && table[1] == 5 + 5 * I);
    double complex a = 3 + 4 * I, b = 1 - 2 * I;
    VERIFIE(a + b == 4 + 2 * I && a - b == 2 + 6 * I && a * b == 11 - 2 * I && a / b == -1 + 2 * I && -a == -3 - 4 * I && +a == a);
    VERIFIE(a != b && !(a == b) && cabs(a) == 5 && conj(a) == 3 - 4 * I);
    float complex f = a; long double complex l = a; double r = a; int k = a; double complex de_f = f, de_l = l;
    VERIFIE(f == 3 + 4 * I && l == a && r == 3 && k == 3 && de_f == a && de_l == a);
    VERIFIE((a ? 1 : 0) && !!a && (CMPLX(0, 0) ? 0 : 1) && (_Bool)b && CMPLX(0, 1) == I && I * I == -1);
    double complex c = a; c += b; VERIFIE(c == 4 + 2 * I); c -= b; c *= b; VERIFIE(c == a * b); c /= b; VERIFIE(c == a);
    double x = 2; x += a; VERIFIE(x == 5); c += 1.5; VERIFIE(c == 4.5 + 4 * I);
    double complex t[3] = { 1, 2, 3 }, *p = t; int i = 0; t[i++] += I; *p++ *= 2; VERIFIE(i == 1 && t[0] == 2 + 2 * I && p == t + 1);
    VERIFIE(carre(a) == -7 + 24 * I && moitie(petit) == 1.5f * I && inverse(2 * I) == -0.5 * I);
    VERIFIE(cinq(1, petit, 2, grand, a) == 7.5 + 5 * I);
    VERIFIE(somme(2, a, l, b, grand) == a + a + b + (double complex)grand);
    double complex (*fp)(double complex) = carre; VERIFIE(fp(I) == -1);
    struct s s = { 'x', 2 - I }, u; u = s; VERIFIE(u.z == 2 - I && creal(u.z) == 2);
    VERIFIE(csqrt(-4) == 2 * I && creal(cexp(0)) == 1);
    VERIFIE(_Generic(a, double complex: 1, double: 2) == 1 && _Generic(f * 2, float complex: 1, default: 0) == 1 && _Generic(f + 1.0, double complex: 1, default: 0) == 1 && _Generic(f + 1.0L, long double complex: 1, default: 0) == 1);
    return BILAN();
}
