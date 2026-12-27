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
