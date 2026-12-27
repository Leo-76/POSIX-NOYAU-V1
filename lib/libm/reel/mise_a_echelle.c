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
