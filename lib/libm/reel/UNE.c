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
