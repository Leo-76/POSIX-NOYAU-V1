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
