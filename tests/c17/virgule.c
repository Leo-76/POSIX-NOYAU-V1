/* nombres a virgule : constantes, calcul, conversions, appels de la bibliotheque et de <math.h> */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <float.h>
#include "verifie.h"
struct point { double x, y; };
struct triple { float a, b, c; };
struct mele { int n; double v; };
static double carre = 1.5 * 1.5, table[] = { 1, 2.5, -3e2, 1.0 / 4 };
static float petit = -0.5f;
static int tronque = 7.9;
static struct mele constante = { 2.7, 3 };
static struct point milieu(struct point a, struct point b) { return (struct point){ (a.x + b.x) / 2, (a.y + b.y) / 2 }; }
static struct triple double_(struct triple t) { t.a *= 2; t.b *= 2; t.c *= 2; return t; }
static struct mele fois(struct mele m, int k) { m.n *= k; m.v *= k; return m; }
static double somme(int n, ...) { va_list a; va_start(a, n); double s = 0; for (int i = 0; i < n; i++) s += va_arg(a, double); va_end(a); return s; }
static double points(int n, ...)
{
    va_list a; va_start(a, n);
    double s = 0;
    for (int i = 0; i < n; i++) { struct point p = va_arg(a, struct point); struct mele m = va_arg(a, struct mele); s = s * 10 + p.x + p.y + m.n + m.v; }
    va_end(a);
    return s;
}
static double dix(double a, double b, double c, double d, double e, double f, double g, double h, double i, float j) { return a + 2 * b + 3 * c + 4 * d + 5 * e + 6 * f + 7 * g + 8 * h + 9 * i + 10 * j; }
static int ordre(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return x < y ? -1 : x > y; }
static int proche(double a, double b) { return fabs(a - b) < 1e-9; }
static int ecrit(const char *attendu, const char *format, ...)
{
    char t[200];
    va_list a; va_start(a, format); vsnprintf(t, sizeof t, format, a); va_end(a);
    if (strcmp(t, attendu)) printf("  ecrit « %s », attendu « %s »\n", t, attendu);
    return !strcmp(t, attendu);
}
int main(void)
{
    double a = 1.0 / 3, b = 2.5e-3, zero = 0.0; float f = 1.1f, g = 7; int i = -7; unsigned u = 4000000000u; unsigned long ul = 18000000000000000000ul;
    VERIFIE(carre == 2.25 && table[1] == 2.5 && table[2] == -300 && table[3] == 0.25 && petit == -0.5f && tronque == 7 && constante.n == 2 && constante.v == 3);
    VERIFIE(ecrit("0.33583333333333332 0.33083333333333331", "%.17g %.17g", a + b, a - b));
    VERIFIE(ecrit("8.10000038 7.70000029 0.157142863", "%.9g %.9g %.9g", f + g, f * g, f / g));
    VERIFIE((double)i == -7.0 && (double)u == 4e9 && (double)ul == 1.8e19 && (float)0x1000001 == 16777216.0f);
    VERIFIE((int)-2.9 == -2 && (unsigned)3e9 == 3000000000u && (long)-9.9e15 == -9900000000000000L && (unsigned long)1.5e19 == 15000000000000000000ul);
    VERIFIE((char)65.9 == 'A' && (short)-300.5f == -300 && (_Bool)0.5 == 1 && (_Bool)zero == 0);
    double inf = 1 / zero, nan = zero / zero, moins = -zero;
    VERIFIE(a < b == 0 && a >= b && a != b && !(a == b) && f > 1 && g <= 7);
    VERIFIE(!(nan < 1) && !(nan <= 1) && !(nan > 1) && !(nan >= 1) && nan != nan && !(nan == nan));
    VERIFIE(!zero && !moins && !!a && !!nan && (a && b) && !(zero || moins));
    int n = 0; for (double x = 2; x; x -= 0.5) n++; VERIFIE(n == 4);
    double x = 1.5; float y = 2.5f; int k = 10;
    x += 2; x *= y; x -= k; x /= 2.5; VERIFIE(proche(x, -0.5));
    k += 2.9; k *= 1.5; VERIFIE(k == 18);
    VERIFIE(x++ == -0.5 && x == 0.5 && ++x == 1.5 && x-- == 1.5 && --x == -0.5);
    VERIFIE(y++ == 2.5f && ++y == 4.5f && -y == -4.5f && +y == 4.5f);
    VERIFIE(sizeof 1.0f == 4 && sizeof x == 8 && sizeof(f + 1) == 4 && sizeof(f + 1.0) == 8 && .5e1 == 5 && 0x1.8p3 == 12);
    VERIFIE(_Generic(f * 2, float: 1, default: 0) && _Generic(f + a, double: 1, default: 0));
    struct point p = milieu((struct point){ 1, 2 }, (struct point){ 3, 6 }); VERIFIE(p.x == 2 && p.y == 4);
    struct triple t = double_((struct triple){ 1, 2, 3 }); VERIFIE(t.a == 2 && t.b == 4 && t.c == 6);
    struct mele m = fois(constante, 4); VERIFIE(m.n == 8 && m.v == 12);
    VERIFIE(somme(10, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, f) > 46.09 && somme(2, g, 0.5) == 7.5);
    VERIFIE(points(5, p, m, p, m, p, m, p, m, p, m) == 26 * 11111);
    VERIFIE(dix(1, 2, 3, 4, 5, 6, 7, 8, 9, 10) == 385);
    /* la bibliotheque, compilee par un autre compilateur */
    VERIFIE(ecrit("3.141590 -0.500 1.234568e+05 1e-07 0x1p+0", "%f %.3f %e %g %a", 3.14159, x, 123456.789, 1e-7, 1.0));
    VERIFIE(ecrit("1 2.5 3 4.5 5 6.5 7 8.5 9 10.5 11 12.5 13 14.5 15 16.5 17 18.5 19", "%d %g %d %g %d %g %d %g %d %g %d %g %d %g %d %g %d %g %d",
        1, 2.5, 3, 4.5, 5, 6.5, 7, 8.5, 9, 10.5, 11, 12.5, 13, 14.5, 15, 16.5, 17, 18.5, 19));
    char *fin; VERIFIE(strtod("2.5x", &fin) == 2.5 && *fin == 'x' && atof("-1e3") == -1000 && strtof("0.25", NULL) == 0.25f);
    double lu; float lf; VERIFIE(sscanf("6.5 -2", "%lf %f", &lu, &lf) == 2 && lu == 6.5 && lf == -2);
    VERIFIE(sqrt(16.0) == 4 && sqrtf(2.25f) == 1.5f && pow(2, 10) == 1024 && floor(-1.5) == -2 && ceil(-1.5) == -1 && fabsf(-2.0f) == 2);
    VERIFIE(proche(sin(M_PI / 6), 0.5) && proche(cos(0), 1) && proche(exp(log(7.0)), 7) && proche(atan2(1, 1), M_PI_4) && hypot(3, 4) == 5 && lround(-2.5) == -3);
    int e; double entiere; VERIFIE(frexp(48, &e) == 0.75 && e == 6 && ldexp(0.75, 6) == 48 && modf(-3.25, &entiere) == -0.25 && entiere == -3);
    qsort(table, 4, sizeof *table, ordre); VERIFIE(table[0] == -300 && table[1] == 0.25 && table[3] == 2.5);
    double (*fonctions[])(double) = { sqrt, fabs }; VERIFIE(fonctions[0](9) == 3 && fonctions[1](-9) == 9);
    VERIFIE(isnan(nan) && !isnan(inf) && isinf(inf) && isinf(-HUGE_VAL) && isfinite(a) && !isfinite(nan) && !isfinite(INFINITY));
    VERIFIE(isnormal(a) && !isnormal(zero) && !isnormal(1e-320) && signbit(moins) && signbit(-1.0f) && !signbit(f));
    VERIFIE(fpclassify(zero) == FP_ZERO && fpclassify(1e-320) == FP_SUBNORMAL && fpclassify(a) == FP_NORMAL && fpclassify(inf) == FP_INFINITE && fpclassify(NAN) == FP_NAN);
    VERIFIE(isgreater(2, 1.0) && isless(f, g) && islessgreater(a, b) && !islessgreater(nan, 1) && !isgreaterequal(nan, 1) && !islessequal(1, nan) && isunordered(nan, 1) && !isunordered(a, b));
    VERIFIE(DBL_MAX > 1e308 && FLT_MAX > 3e38f && DBL_EPSILON + 1 != 1 && DBL_EPSILON / 2 + 1 == 1 && DBL_MANT_DIG == 53 && FLT_DIG == 6 && DBL_MIN > 0);
    return BILAN();
}
