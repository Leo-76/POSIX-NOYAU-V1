/* fonctions mathematiques : calculees en long double avec les instructions x87, puis arrondies au type voulu */
#include <libc.h>
#include <math.h>
#include "libm_const.h"

typedef long double L;
int signgam;
#define PI     3.14159265358979323846264338327950288L
#define LN2    0.693147180559945309417232121458176568L
#define LOG2E  1.44269504088896340735992468100189214L
#define LOG102 0.301029995663981195213738894724493027L
#define INF __builtin_infl()
#define NANL_ __builtin_nanl("")

/* ---------- instructions ---------- */
static L x_sqrt(L x) { __asm__("fsqrt" : "+t"(x)); return x; }
static L x_abs(L x) { return __builtin_fabsl(x); }
static L x_rint(L x) { __asm__("frndint" : "+t"(x)); return x; }
static L x_scale(L x, int n) { __asm__("fildl %1; fxch; fscale; fstp %%st(1)" : "+t"(x) : "m"(n)); return x; }
static L x_yl2x(L x, L y) { L r; __asm__("fyl2x" : "=t"(r) : "0"(x), "u"(y) : "st(1)"); return r; }      /* y log2 x */
static L x_yl2xp1(L x, L y) { L r; __asm__("fyl2xp1" : "=t"(r) : "0"(x), "u"(y) : "st(1)"); return r; }  /* y log2 (1+x) */
static L x_2xm1(L x) { __asm__("f2xm1" : "+t"(x)); return x; }
static L x_atan2(L y, L x) { L r; __asm__("fpatan" : "=t"(r) : "0"(x), "u"(y) : "st(1)"); return r; }
static L x_sin(L x) { __asm__("fsin" : "+t"(x)); return x; }
static L x_cos(L x) { __asm__("fcos" : "+t"(x)); return x; }
static L x_tan(L x) { L un; __asm__("fptan" : "=t"(un), "=u"(x) : "0"(x)); return x; }
static L arrondi_vers(L x, int mode)     /* 0 pres, 1 bas, 2 haut, 3 zero */
{
    unsigned short avant, apres;
    __asm__ volatile("fnstcw %0" : "=m"(avant));
    apres = (avant & ~0x0c00) | mode << 10;
    __asm__ volatile("fldcw %0" :: "m"(apres));
    __asm__ volatile("frndint" : "+t"(x));
    __asm__ volatile("fldcw %0" :: "m"(avant));
    return x;
}

/* ---------- exponentielles et logarithmes ---------- */
static L e_exp2(L x)
{
    if (__builtin_isnan(x)) return x;
    if (x > 20000) return x_scale(1, 40000);
    if (x < -20000) return x_scale(1, -40000);
    L n = x_rint(x);
    return x_scale(1 + x_2xm1(x - n), (int)n);
}
static L e_exp(L x)
{
    if (__builtin_isnan(x)) return x;
    if (x > 20000 || x < -20000) return e_exp2(x);
    L n = x_rint(x * LOG2E), r = (x - n * LN2_1) - n * LN2_2;
    return x_scale(1 + x_2xm1(r * LOG2E), (int)n);
}
static L e_expm1(L x) { return x == 0 ? x : x_abs(x) < 0.5L ? x_2xm1(x * LOG2E) : e_exp(x) - 1; }
static L e_log(L x) { return x_yl2x(x, LN2); }
static L e_log2(L x) { return x_yl2x(x, 1); }
static L e_log10(L x) { return x_yl2x(x, LOG102); }
static L e_log1p(L x) { return x == 0 ? x : x_abs(x) < 0.29L ? x_yl2xp1(x, LN2) : e_log(1 + x); }
static L e_pow(L x, L y)
{
    if (y == 0 || x == 1) return 1;
    if (__builtin_isnan(x) || __builtin_isnan(y)) return x + y;
    if (__builtin_isinf(y)) { L a = x_abs(x); return a == 1 ? 1 : (a < 1) == (y < 0) ? INF : 0; }
    int entier = x_rint(y) == y, impair = entier && x_abs(y) < 0x1p64L && x_rint(y / 2) != y / 2;
    if (x == 0 || __builtin_isinf(x)) {
        L r = (x == 0) == (y < 0) ? INF : 0;
        if (x == 0 && y < 0) r = 1 / (L)0;              /* leve l'exception de division par zero */
        return impair && __builtin_signbitl(x) ? -r : r;
    }
    if (x < 0 && !entier) return (x - x) / (x - x);
    if (entier && x_abs(y) <= 64) {                     /* exact pour les petites puissances entieres */
        L r = 1, b = x;
        for (int n = (int)x_abs(y); n; n >>= 1, b *= b) if (n & 1) r *= b;
        if (__builtin_isfinite(r) && r != 0) return y < 0 ? 1 / r : r;
    }
    L r = e_exp2(x_yl2x(x_abs(x), y));
    return x < 0 && impair ? -r : r;
}
static L e_cbrt(L x)
{
    if (x == 0 || !__builtin_isfinite(x)) return x;
    L a = x_abs(x), r = e_exp2(e_log2(a) / 3);
    r -= (r - a / (r * r)) / 3;
    return __builtin_signbitl(x) ? -r : r;
}
static L e_hypot(L x, L y)
{
    x = x_abs(x); y = x_abs(y);
    if (__builtin_isinf(x) || __builtin_isinf(y)) return INF;
    if (__builtin_isnan(x) || __builtin_isnan(y)) return x + y;
    if (x < y) { L t = x; x = y; y = t; }
    if (y == 0) return x;
    L r = y / x;
    return x * x_sqrt(1 + r * r);
}

/* ---------- trigonometrie ---------- */
/* r dans [-pi/4, pi/4] et quadrant tels que x = r + quadrant * pi/2 */
static L reduit(L x, int *quadrant)
{
    L a = x_abs(x);
    *quadrant = 0;
    if (a <= PI / 4) return x;
    if (a < 0x1p20L) {
        L k = x_rint(x * (2 / PI));
        *quadrant = (int)((long)k & 3);
        return ((x - k * PIO2_1) - k * PIO2_2) - k * PIO2_3;
    }
    union { L d; struct { unsigned long long m; unsigned short es; } b; } u = { a };
    int e = (u.b.es & 0x7fff) - 16383 - 63;
    int w = e > 2 ? (e - 2) / 32 : 0;
    if (w + 6 > (int)(sizeof deux_sur_pi / sizeof *deux_sur_pi)) {      /* au-dela de 2^1200 : reduction approchee */
        L r = x, p = PI / 2;
        unsigned short s;
        do __asm__("fprem1; fnstsw %1" : "+t"(r), "=a"(s) : "u"(p)); while (s & 0x400);
        *quadrant = ((s >> 14 & 1) << 1) | (s >> 9 & 1);
        return r;
    }
    unsigned prod[9] = { 0 }, m[2] = { (unsigned)u.b.m, (unsigned)(u.b.m >> 32) };
    for (int j = 0; j < 2; j++) {
        unsigned long long c = 0;
        for (int i = 0; i < 6; i++) {
            c += (unsigned long long)deux_sur_pi[w + 5 - i] * m[j] + prod[i + j];
            prod[i + j] = (unsigned)c; c >>= 32;
        }
        prod[6 + j] = (unsigned)c;
    }
    int point = 32 * (w + 6) - e;               /* position de la virgule dans le produit */
    #define BIT_(k) ((prod[(k) / 32] >> ((k) % 32)) & 1u)
    int q = BIT_(point) | BIT_(point + 1) << 1, moitie = BIT_(point - 1);
    L f = 0, poids = 0.5L;
    for (int k = point - 1; k >= 0 && k >= point - 140; k--, poids /= 2)     /* 1 - f si f >= 1/2 */
        if (BIT_(k) != (unsigned)moitie) f += poids;
    #undef BIT_
    if (moitie) f = -f, q++;
    L r = f * (PI / 2);
    if (__builtin_signbitl(x)) r = -r, q = -q;
    *quadrant = q & 3;
    return r;
}
static L e_sin(L x)
{
    if (x == 0) return x;
    if (!__builtin_isfinite(x)) return x - x;
    int q; L r = reduit(x, &q), v = q & 1 ? x_cos(r) : x_sin(r);
    return q & 2 ? -v : v;
}
static L e_cos(L x)
{
    if (!__builtin_isfinite(x)) return x - x;
    int q; L r = reduit(x, &q), v = q & 1 ? x_sin(r) : x_cos(r);
    return (q + 1) & 2 ? -v : v;
}
static L e_tan(L x)
{
    if (x == 0) return x;
    if (!__builtin_isfinite(x)) return x - x;
    int q; L r = reduit(x, &q), t = x_tan(r);
    return q & 1 ? -1 / t : t;
}
static L e_atan(L x) { return x_atan2(x, 1); }
static L e_atan2(L y, L x) { return x_atan2(y, x); }
static L e_asin(L x) { return x_abs(x) > 1 ? (x - x) / (x - x) : x_atan2(x, x_sqrt((1 - x) * (1 + x))); }
static L e_acos(L x) { return x_abs(x) > 1 ? (x - x) / (x - x) : x_atan2(x_sqrt((1 - x) * (1 + x)), x); }

/* ---------- hyperboliques ---------- */
static L signe_de(L v, L x) { return __builtin_copysignl(v, x); }
static L e_sinh(L x)
{
    L a = x_abs(x), v;
    if (x == 0 || !__builtin_isfinite(x)) return x;
    if (a < 22) { L t = e_expm1(a); v = (t + t / (t + 1)) / 2; }
    else v = e_exp(a - LN2);
    return signe_de(v, x);
}
static L e_cosh(L x)
{
    L a = x_abs(x);
    if (a < 22) { L t = e_exp(a); return (t + 1 / t) / 2; }
    return e_exp(a - LN2);
}
static L e_tanh(L x)
{
    if (x == 0 || __builtin_isnan(x)) return x;
    L a = x_abs(x), t = a > 40 ? 0 : e_expm1(2 * a);
    return signe_de(a > 40 ? 1 : t / (t + 2), x);
}
static L e_asinh(L x)
{
    L a = x_abs(x);
    if (x == 0 || !__builtin_isfinite(x)) return x;
    return signe_de(a > 0x1p32L ? e_log(a) + LN2 : e_log1p(a + a * a / (1 + x_sqrt(1 + a * a))), x);
}
static L e_acosh(L x)
{
    if (x < 1) return (x - x) / (x - x);
    if (x > 0x1p32L) return e_log(x) + LN2;
    L t = x - 1;
    return e_log1p(t + x_sqrt(t * (t + 2)));
}
static L e_atanh(L x)
{
    L a = x_abs(x);
    if (x == 0) return x;
    if (a > 1) return (x - x) / (x - x);
    return signe_de(e_log1p(2 * a / (1 - a)) / 2, x);
}

/* ---------- erf et gamma ---------- */
static L serie_erf(L a)            /* serie a termes positifs, sans annulation */
{
    L t = a, s = a, q = 2 * a * a;
    for (int n = 1; n < 200 && t > s * 1e-21L; n++) t *= q / (2 * n + 1), s += t;
    return s * e_exp(-a * a) * (2 / x_sqrt(PI));
}
static L fraction_erfc(L a)        /* fraction continue, pour a >= 2 */
{
    L f = a;
    for (int n = a < 3 ? 160 : a < 6 ? 80 : 40; n; n--) f = a + (L)n / 2 / f;
    return e_exp(-a * a) / (x_sqrt(PI) * f);
}
static L e_erf(L x)
{
    L a = x_abs(x);
    if (x == 0 || __builtin_isnan(x)) return x;
    return signe_de(a < 2.5L ? serie_erf(a) : a > 7 ? 1 : 1 - fraction_erfc(a), x);
}
static L e_erfc(L x)
{
    if (__builtin_isnan(x)) return x;
    if (__builtin_isinf(x)) return x > 0 ? 0 : 2;
    if (x < 2) return x > -2.5L ? 1 - (x < 0 ? -serie_erf(-x) : serie_erf(x)) : x < -7 ? 2 : 2 - fraction_erfc(-x);
    return fraction_erfc(x);
}
static L sin_pi(L x)               /* sin(pi x), exact aux entiers */
{
    L r = x - 2 * x_rint(x / 2);
    if (r > 0.5L) r = 1 - r; else if (r < -0.5L) r = -1 - r;
    return x_sin(PI * r);
}
static L stirling(L z)             /* log gamma pour z >= 16 */
{
    static const L b[] = { 1.0L / 12, -1.0L / 360, 1.0L / 1260, -1.0L / 1680, 1.0L / 1188, -691.0L / 360360, 1.0L / 156, -3617.0L / 122400 };
    L w = 1 / (z * z), s = 0;
    for (int i = 7; i >= 0; i--) s = s * w + b[i];
    return (z - 0.5L) * e_log(z) - z + 0.918938533204672741780329736405617640L + s / z;
}
static L log_gamma_pres_de_2(L t)  /* log gamma(2+t), |t| <= 1/4 */
{
    L s = 0, p = -t;
    for (int k = 2; k < 34; k++) p *= -t, s += zeta_moins_un[k] * p / k;
    return 0.422784335098467139393487909917597569L * t + s;
}
static L log_gamma_positif(L x)    /* x >= 0.5 */
{
    if (x >= 0.75L && x <= 1.25L) return log_gamma_pres_de_2(x - 1) - e_log1p(x - 1);
    if (x >= 1.75L && x <= 2.25L) return log_gamma_pres_de_2(x - 2);
    L p = 1;
    while (x < 16) p *= x, x += 1;
    return stirling(x) - e_log(p);
}
static L e_lgamma(L x)
{
    signgam = 1;
    if (__builtin_isnan(x)) return x;
    if (__builtin_isinf(x)) return INF;
    if (x >= 0.5L) return log_gamma_positif(x);
    if (x == x_rint(x) && x <= 0) { if (x == 0 && __builtin_signbitl(x)) signgam = -1; return 1 / x_abs(x * 0); }
    L s = sin_pi(x);
    if (x_abs(x) < 1e-6L) { if (x < 0) signgam = -1; return -e_log(x_abs(x)) - 0.577215664901532860606512090082402431L * x; }
    if (s < 0) signgam = -1;
    return e_log(PI / x_abs(s)) - log_gamma_positif(1 - x);
}
static L e_tgamma(L x)
{
    if (__builtin_isnan(x) || x == INF) return x;
    if (x == 0) return 1 / x;
    if (x == x_rint(x)) {
        if (x < 0) return (x - x) / (x - x);
        if (x <= 30) { L r = 1; for (int i = 2; i < (int)x; i++) r *= i; return r; }
    }
    if (x == -INF) return (x - x) / (x - x);
    if (x > 2000) return x_scale(1, 40000);
    if (x >= 0.5L) {
        L p = 1;
        while (x < 16) p *= x, x += 1;
        return e_exp(stirling(x)) / p;
    }
    if (x < -2000) return sin_pi(x) < 0 ? -0.0L : 0.0L;
    return PI / (sin_pi(x) * e_tgamma(1 - x));
}

/* ---------- Bessel : recurrence descendante de Miller, puis developpement asymptotique ---------- */
/* J0 .. Jmax calcules d'un coup ; rend aussi les sommes de Neumann pour Y0 et Y1 */
static L miller(L x, int voulu, L *j0, L *j1, L *s0, L *s1)
{
    int haut = (int)(x > voulu ? x : voulu) + 60;
    haut += haut & 1;
    L suivant = 0, ici = 1e-30L, somme = 0, garde = 0, a = 0, b = 0;
    for (int n = haut; n > 0; n--) {
        /* ici = J(n), suivant = J(n+1), a une constante pres */
        if (n == voulu) garde = ici;
        if (!(n & 1)) { somme += 2 * ici; if (s0) a += (n / 2 & 1 ? -ici : ici) / (n / 2); }
        else if (s1) {
            int k = (n + 1) / 2;                       /* terme J(2k-1) - J(2k+1) */
            b += (k & 1 ? -ici : ici) / (2 * k);
            if (n > 1) { int h = (n - 1) / 2; b -= (h & 1 ? -ici : ici) / (2 * h); }
        }
        L avant = 2 * n / x * ici - suivant;
        suivant = ici; ici = avant;
        if (x_abs(ici) > 0x1p4000L) {
            ici *= 0x1p-4000L; suivant *= 0x1p-4000L; somme *= 0x1p-4000L; garde *= 0x1p-4000L; a *= 0x1p-4000L; b *= 0x1p-4000L;
        }
    }
    somme += ici;
    if (voulu == 0) garde = ici;
    if (j0) *j0 = ici / somme;
    if (j1) *j1 = suivant / somme;
    if (s0) *s0 = a / somme;
    if (s1) *s1 = b / somme;
    return garde / somme;
}
static void asymptotique(int nu, L x, L *j, L *y)
{
    L mu = 4.0L * nu * nu, P = 1, Q = 0, t = 1;
    for (int k = 1; k < 30; k++) {
        L avant = x_abs(t);
        t *= (mu - (L)(2 * k - 1) * (2 * k - 1)) / (k * 8 * x);
        if (x_abs(t) > avant) break;
        if (k & 1) Q += (k / 2 & 1 ? -t : t); else P += (k / 2 & 1 ? -t : t);
    }
    /* chi = x - nu pi/2 - pi/4, developpe pour garder la precision de la reduction */
    L s = e_sin(x), c = e_cos(x), r = x_sqrt(1 / (PI * x));
    L cc = nu ? s - c : c + s, ss = nu ? -s - c : s - c;      /* sqrt(2) cos chi, sqrt(2) sin chi */
    if (j) *j = r * (P * cc - Q * ss);
    if (y) *y = r * (P * ss + Q * cc);
}
static L e_jn2(int n, L x)
{
    int neg = 0;
    if (n < 0) n = -n, neg = n & 1;
    if (x < 0) x = -x, neg ^= n & 1;
    L v;
    if (__builtin_isnan(x)) return x;
    if (__builtin_isinf(x)) v = 0;
    else if (x == 0) v = n ? 0 : 1;
    else if (x >= 30 && n <= 1) asymptotique(n, x, &v, NULL);
    else if (x > 1000 && n < x) {
        L a, b;
        asymptotique(0, x, &a, NULL); asymptotique(1, x, &b, NULL);
        for (int k = 1; k < n; k++) { L c = 2 * k / x * b - a; a = b; b = c; }
        v = b;
    } else if (n > 100000) v = 0;
    else v = miller(x, n, NULL, NULL, NULL, NULL);
    return neg ? -v : v;
}
static L e_yn2(int n, L x)
{
    int neg = 0;
    if (n < 0) n = -n, neg = n & 1;
    if (__builtin_isnan(x)) return x;
    if (x < 0) return (x - x) / (x - x);
    if (x == 0) return neg ? INF : -1 / x_abs(x);
    if (__builtin_isinf(x)) return 0;
    L a, b;
    if (x >= 30) { asymptotique(0, x, NULL, &a); asymptotique(1, x, NULL, &b); }
    else {
        L j0, j1, s0, s1;
        miller(x, 0, &j0, &j1, &s0, &s1);
        L lg = e_log(x / 2) + 0.577215664901532860606512090082402431L;
        a = (2 / PI) * lg * j0 - (4 / PI) * s0;
        b = -((2 / PI) * (j0 / x - lg * j1) - (4 / PI) * s1);
    }
    L v = n ? b : a;
    for (int k = 1; k < n && __builtin_isfinite(v); k++) { L c = 2 * k / x * b - a; a = b; b = v = c; }
    return neg ? -v : v;
}
static L e_j0(L x) { return e_jn2(0, x); }
static L e_j1(L x) { return e_jn2(1, x); }
static L e_y0(L x) { return e_yn2(0, x); }
static L e_y1(L x) { return e_yn2(1, x); }

/* ---------- controle des erreurs : errno en plus des exceptions du processeur ---------- */
static void controle(L r, L x, L y, int sous)
{
    if (__builtin_isnan(r)) { if (!__builtin_isnan(x) && !__builtin_isnan(y)) errno = EDOM; }
    else if (__builtin_isinf(r)) { if (__builtin_isfinite(x) && __builtin_isfinite(y)) errno = ERANGE; }
    else if (sous) errno = ERANGE;
}
#define SORTIE(T, sous_min) T r = (T)v; controle(r, x, y, sous_min && v != 0 && (v < 0 ? -v : v) < sous_min)
#define UNE(nom) \
    float nom##f(float x) { L v = e_##nom(x), y = 0; SORTIE(float, __FLT_MIN__); return r; } \
    double nom(double x) { L v = e_##nom(x), y = 0; SORTIE(double, __DBL_MIN__); return r; } \
    L nom##l(L x) { L v = e_##nom(x), y = 0; SORTIE(L, __LDBL_MIN__); return r; }
#define DEUX(nom) \
    float nom##f(float x, float y) { L v = e_##nom(x, y); SORTIE(float, __FLT_MIN__); return r; } \
    double nom(double x, double y) { L v = e_##nom(x, y); SORTIE(double, __DBL_MIN__); return r; } \
    L nom##l(L x, L y) { L v = e_##nom(x, y); SORTIE(L, __LDBL_MIN__); return r; }
UNE(exp) UNE(exp2) UNE(expm1) UNE(log) UNE(log2) UNE(log10) UNE(log1p) UNE(cbrt)
UNE(sin) UNE(cos) UNE(tan) UNE(atan) UNE(asin) UNE(acos) UNE(sinh) UNE(cosh) UNE(tanh) UNE(asinh) UNE(acosh) UNE(atanh)
UNE(erf) UNE(erfc) UNE(lgamma) UNE(tgamma)
DEUX(pow) DEUX(hypot) DEUX(atan2)
double j0(double x) { return (double)e_j0(x); }
double j1(double x) { return (double)e_j1(x); }
double jn(int n, double x) { return (double)e_jn2(n, x); }
double y0(double x) { L v = e_y0(x), y = 0; SORTIE(double, __DBL_MIN__); return r; }
double y1(double x) { L v = e_y1(x), y = 0; SORTIE(double, __DBL_MIN__); return r; }
double yn(int n, double x) { L v = e_yn2(n, x), y = 0; SORTIE(double, __DBL_MIN__); return r; }

/* ---------- operations exactes ---------- */
#define TROIS_TYPES(nom, corps) \
    float nom##f(float x) { return (float)(corps); } \
    double nom(double x) { return (double)(corps); } \
    L nom##l(L x) { return (corps); }
float sqrtf(float x) { if (x < 0) errno = EDOM; __asm__("sqrtss %1, %0" : "=x"(x) : "x"(x)); return x; }
double sqrt(double x) { if (x < 0) errno = EDOM; __asm__("sqrtsd %1, %0" : "=x"(x) : "x"(x)); return x; }
L sqrtl(L x) { if (x < 0) errno = EDOM; return x_sqrt(x); }
TROIS_TYPES(floor, __builtin_isfinite(x) ? arrondi_vers(x, 1) : (L)x)
TROIS_TYPES(ceil, __builtin_isfinite(x) ? arrondi_vers(x, 2) : (L)x)
TROIS_TYPES(trunc, __builtin_isfinite(x) ? arrondi_vers(x, 3) : (L)x)
TROIS_TYPES(rint, x_rint(x))
static L proche(L x)
{
    unsigned short etat[14];
    __asm__ volatile("fnstenv %0" : "=m"(etat));
    L r = x_rint(x);
    __asm__ volatile("fldenv %0" :: "m"(etat));      /* sans lever l'exception d'inexactitude */
    return r;
}
TROIS_TYPES(nearbyint, proche(x))
static L loin_de_zero(L x)
{
    if (!__builtin_isfinite(x)) return x;
    L t = arrondi_vers(x, 3);
    if (x_abs(x - t) >= 0.5L) t += signe_de(1, x);
    return signe_de(t, x);
}
TROIS_TYPES(round, loin_de_zero(x))
static long en_entier(L v) { long long r; __asm__ volatile("fistpll %0" : "=m"(r) : "t"(v) : "st"); return r; }
#define ENTIERS(T, nom, corps) \
    T nom##f(float x) { return corps; } T nom(double x) { return corps; } T nom##l(L x) { return corps; }
ENTIERS(long, lrint, en_entier(x))
ENTIERS(long long, llrint, en_entier(x))
ENTIERS(long, lround, en_entier(loin_de_zero(x)))
ENTIERS(long long, llround, en_entier(loin_de_zero(x)))
#define BINAIRE(nom, corps) \
    float nom##f(float x, float y) { return (float)(corps); } \
    double nom(double x, double y) { return (double)(corps); } \
    L nom##l(L x, L y) { return (corps); }
static L reste(L x, L y, int au_pres, int *quo)
{
    if (quo) *quo = 0;
    if (__builtin_isnan(x) || __builtin_isnan(y)) return x + y;
    if (__builtin_isinf(x) || y == 0) { errno = EDOM; return (x - x) / (x - x); }
    if (__builtin_isinf(y)) return x;
    L r = x; unsigned short s;
    do {
        if (au_pres) __asm__("fprem1; fnstsw %1" : "+t"(r), "=a"(s) : "u"(y));
        else __asm__("fprem; fnstsw %1" : "+t"(r), "=a"(s) : "u"(y));
    } while (s & 0x400);
    if (quo) {
        int q = (s >> 8 & 1) << 2 | (s >> 14 & 1) << 1 | (s >> 9 & 1);
        *quo = __builtin_signbitl(x) != __builtin_signbitl(y) ? -q : q;
    }
    return r == 0 ? signe_de(r, x) : r;
}
BINAIRE(fmod, reste(x, y, 0, NULL))
BINAIRE(remainder, reste(x, y, 1, NULL))
float remquof(float x, float y, int *q) { return (float)reste(x, y, 1, q); }
double remquo(double x, double y, int *q) { return (double)reste(x, y, 1, q); }
L remquol(L x, L y, int *q) { return reste(x, y, 1, q); }
BINAIRE(copysign, __builtin_copysignl(x, y))
BINAIRE(fmax, __builtin_isnan(x) ? y : __builtin_isnan(y) ? x : __builtin_isgreater(x, y) || (x == y && __builtin_signbitl(y)) ? x : y)
BINAIRE(fmin, __builtin_isnan(x) ? y : __builtin_isnan(y) ? x : __builtin_isless(x, y) || (x == y && __builtin_signbitl(x)) ? x : y)
float fdimf(float x, float y) { if (__builtin_isnan(x) || __builtin_isnan(y)) return x + y; float r = x > y ? x - y : 0; if (__builtin_isinf(r) && __builtin_isfinite(x) && __builtin_isfinite(y)) errno = ERANGE; return r; }
double fdim(double x, double y) { if (__builtin_isnan(x) || __builtin_isnan(y)) return x + y; double r = x > y ? x - y : 0; if (__builtin_isinf(r) && __builtin_isfinite(x) && __builtin_isfinite(y)) errno = ERANGE; return r; }
L fdiml(L x, L y) { if (__builtin_isnan(x) || __builtin_isnan(y)) return x + y; L r = x > y ? x - y : 0; if (__builtin_isinf(r) && __builtin_isfinite(x) && __builtin_isfinite(y)) errno = ERANGE; return r; }
TROIS_TYPES(fabs, x_abs(x))
float nanf(const char *s) { return __builtin_nanf(""); }
double nan(const char *s) { return __builtin_nan(""); }
L nanl(const char *s) { return NANL_; }

/* ---------- exposants ---------- */
#define ECHELLE(T, suf, mini) \
    T scalbln##suf(T x, long n) { L v = __builtin_isfinite(x) && x != 0 ? x_scale(x, n > 100000 ? 100000 : n < -100000 ? -100000 : (int)n) : (L)x; \
        T r = (T)v; controle(r, x, 0, v != 0 && x_abs(v) < mini); if (r == 0 && x != 0) errno = ERANGE; return r; } \
    T scalbn##suf(T x, int n) { return scalbln##suf(x, n); } \
    T ldexp##suf(T x, int n) { return scalbln##suf(x, n); } \
    T frexp##suf(T x, int *e) { *e = 0; if (x == 0 || !__builtin_isfinite(x)) return x; L m = x, p; \
        __asm__("fxtract" : "=t"(m), "=u"(p) : "0"(m)); *e = (int)p + 1; return (T)(m / 2); } \
    int ilogb##suf(T x) { if (x == 0) { errno = EDOM; return FP_ILOGB0; } if (__builtin_isnan(x)) { errno = EDOM; return FP_ILOGBNAN; } \
        if (__builtin_isinf(x)) { errno = EDOM; return __INT_MAX__; } int e; frexp##suf(x, &e); return e - 1; } \
    T logb##suf(T x) { if (__builtin_isnan(x)) return x; if (__builtin_isinf(x)) return (T)x_abs(x); \
        if (x == 0) { errno = ERANGE; return (T)(-1 / x_abs(x)); } int e; frexp##suf(x, &e); return (T)(e - 1); } \
    T modf##suf(T x, T *ent) { if (__builtin_isinf(x)) { *ent = x; return (T)signe_de(0, x); } \
        T t = __builtin_isnan(x) ? x : (T)arrondi_vers(x, 3); *ent = t; return (T)signe_de(x - t, x); }
ECHELLE(float, f, __FLT_MIN__)
ECHELLE(double, , __DBL_MIN__)
ECHELLE(L, l, __LDBL_MIN__)

/* ---------- valeur voisine ---------- */
#define VOISIN(T, U, nom, TY, mini) \
    T nom(T x, TY y) { \
        if (__builtin_isnan(x) || __builtin_isnan(y)) return x + (T)y; \
        if ((L)x == (L)y) return (T)y; \
        union { T f; U u; } v = { x }; \
        if (x == 0) { v.u = 1; if (y < 0) v.f = -v.f; } \
        else if (((L)y > (L)x) == (x > 0)) v.u++; else v.u--; \
        if (__builtin_isinf(v.f) && __builtin_isfinite(x)) errno = ERANGE; \
        else if ((v.f < 0 ? -v.f : v.f) < mini) errno = ERANGE; \
        return v.f; }
VOISIN(float, unsigned, nextafterf, float, __FLT_MIN__)
VOISIN(float, unsigned, nexttowardf, L, __FLT_MIN__)
VOISIN(double, unsigned long, nextafter, double, __DBL_MIN__)
VOISIN(double, unsigned long, nexttoward, L, __DBL_MIN__)
L nextafterl(L x, L y)
{
    if (__builtin_isnan(x) || __builtin_isnan(y)) return x + y;
    if (x == y) return y;
    union { L f; struct { unsigned long m; unsigned short es; } b; } v = { x };
    if (x == 0) { v.b.m = 1; v.b.es = y < 0 ? 0x8000 : 0; }
    else if ((y > x) == (x > 0)) {                  /* s'eloigner de zero */
        v.b.m++;
        if (!v.b.m) v.b.m = 1UL << 63, v.b.es++;
        else if (!(v.b.es & 0x7fff) && v.b.m >> 63) v.b.es++;
    } else {
        if (v.b.m == 1UL << 63 && (v.b.es & 0x7fff) > 1) v.b.m = ~0UL, v.b.es--;
        else { v.b.m--; if ((v.b.es & 0x7fff) && !(v.b.m >> 63)) v.b.es &= 0x8000; }
    }
    if (__builtin_isinf(v.f) || x_abs(v.f) < __LDBL_MIN__) errno = ERANGE;
    return v.f;
}
L nexttowardl(L x, L y) { return nextafterl(x, y); }
