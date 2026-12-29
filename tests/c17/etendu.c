/* long double : le format etendu de 80 bits du x87 */
#include <math.h>
#include <float.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "verifie.h"
static long double s1 = 1.5L, s2 = 1.0L / 3, s3 = -2;
static long double tab[3] = { 1, 2.5, 3.5L };
static int si = (int)2.9L;
struct st { char c; long double x; };
struct seul { long double x; };
static long double carre(long double x) { return x * x; }
static long double melange(int a, long double b, double c, long double d, float e, int f, int g, int h, int i, int j, long double k)
{ return a + b * 10 + c * 100 + d * 1000 + e * 10000 + f + g + h + i + j + k / 2; }
static struct seul emballe(long double x) { struct seul s = { x }; return s; }
static struct st fabrique(long double x) { struct st s = { 'c', x }; return s; }
static long double somme_va(int n, ...)
{
    va_list a; va_start(a, n);
    long double s = 0;
    for (int i = 0; i < n; i++) { s += va_arg(a, long double); s += va_arg(a, int); }
    va_end(a);
    return s;
}
int main(void)
{
    VERIFIE(sizeof(long double) == 16 && _Alignof(long double) == 16);
    VERIFIE(s1 == 1.5L && s3 == -2 && tab[1] == 2.5 && tab[2] == 3.5 && si == 2 && s2 * 3 != 0);
    long double a = 1, b = 3, q = a / b;
    VERIFIE(q != (double)q && (double)q == 1.0 / 3 && s2 == q);
    VERIFIE(a + b == 4 && a - b == -2 && b - a == 2 && a * b == 3 && b / 2 == 1.5L);
    VERIFIE(a < b && a <= b && b > a && b >= a && !(a > b) && a != b && !(a == b) && -a == -1 && !(!a) && (a ? 1 : 0));
    long double grand = 18446744073709551615UL;          /* 64 bits de mantisse */
    VERIFIE(grand == 18446744073709551615.0L && (unsigned long)grand == 18446744073709551615UL && grand - 1 != grand);
    unsigned long u = 1UL << 63; long double lu = u; long n = -5; long double ln = n;
    VERIFIE((unsigned long)lu == u && ln == -5 && (long)ln == -5 && (int)-2.7L == -2 && (unsigned)3000000000.5L == 3000000000u && (char)65.9L == 'A');
    float f = q; double d = q; long double depuis = f;
    VERIFIE(f == 1.0f / 3 && d == 1.0 / 3 && depuis == f && (_Bool)q == 1 && (_Bool)(a - 1) == 0);
    long double x = 10;
    VERIFIE(x++ == 10 && x == 11 && ++x == 12 && x-- == 12 && --x == 10);
    x += 5; x *= 2; x -= 1; x /= 4; VERIFIE(x == 7.25L);
    int e = 10; e += 2.5L; double dd = 1; dd += 0.5L; VERIFIE(e == 12 && dd == 1.5);
    long double y = (x = 1) + 1; long double z = x; x = 100; VERIFIE(y == 2 && z == 1);
    VERIFIE(carre(3) == 9 && carre(q) > 0.111L && carre(carre(2)) == 16);
    VERIFIE(melange(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11) == 1 + 20 + 300 + 4000 + 50000 + 40 + 5.5L);
    VERIFIE(emballe(q).x == q && fabrique(7).x == 7 && fabrique(7).c == 'c');
    VERIFIE(somme_va(3, 1.0L, 2, 3.0L, 4, 5.0L, 6) == 21);
    long double (*pf)(long double) = carre; long double *p = &tab[0];
    VERIFIE(pf(5) == 25 && *p++ == 1 && *p == 2.5);
    struct st v[2] = { { 'a', 1.25L }, { 'b' } }; v[1] = v[0]; VERIFIE(v[1].x == 1.25L);
    char t[80]; snprintf(t, sizeof t, "%.18Lf %Lg %.2f", q, 1.5L, (double)b);
    VERIFIE(!strcmp(t, "0.333333333333333333 1.5 3.00"));
    VERIFIE(strtold("2.5", 0) * 2 == 5 && sqrtl(16) == 4 && fabsl(-q) == q && powl(2, 10) == 1024);
    long double inf = HUGE_VALL, nn = inf - inf, petit = LDBL_MIN / 4;
    VERIFIE(isinf(inf) && !isinf(q) && isnan(nn) && !isnan(q) && isfinite(q) && !isfinite(inf) && !isfinite(nn));
    VERIFIE(isnormal(q) && !isnormal(petit) && !isnormal(0.0L) && signbit(-q) && !signbit(q) && fpclassify(petit) == FP_SUBNORMAL);
    VERIFIE(fpclassify(0.0L) == FP_ZERO && fpclassify(nn) == FP_NAN && fpclassify(inf) == FP_INFINITE && fpclassify(q) == FP_NORMAL);
    VERIFIE(nn != nn && !(nn < 1) && !(nn == nn) && !isless(nn, 1.0L) && isunordered(nn, q) && LDBL_MAX > DBL_MAX && 1 + LDBL_EPSILON > 1);
    VERIFIE(_Generic(q, long double: 1, double: 2) == 1 && _Generic(q + 1.0, long double: 1, default: 0) == 1 && sizeof(a + 1) == 16);
    int k = 0; while (a < 100) { a = a * 2 + 0; k++; } VERIFIE(k == 7 && a == 128);
    return BILAN();
}
