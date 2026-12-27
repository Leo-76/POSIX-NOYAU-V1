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
