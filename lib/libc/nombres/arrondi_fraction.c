/* ---------- lecture ---------- */
#define LG 2400                                  /* limbes de 32 bits */
struct grand { int n; unsigned v[LG]; };
static void mul_add(struct grand *a, unsigned f, unsigned plus)
{
    u64_ r = plus;
    for (int i = 0; i < a->n; i++) { r += (u64_)a->v[i] * f; a->v[i] = (unsigned)r; r >>= 32; }
    if (r && a->n < LG) a->v[a->n++] = (unsigned)r;
}
static int bits_de(const struct grand *a) { return a->n ? 32 * a->n - __builtin_clz(a->v[a->n - 1]) : 0; }
static void decale(struct grand *a, int k)
{
    if (!a->n || k <= 0) return;
    int m = k / 32, b = k % 32, n = a->n + m + 1;
    if (n > LG) n = LG;
    for (int i = n - 1; i >= 0; i--) {
        int j = i - m;
        u64_ haut = j >= 0 && j < a->n ? a->v[j] : 0, bas = j > 0 && j - 1 < a->n ? a->v[j - 1] : 0;
        a->v[i] = (unsigned)(haut << b | (b ? bas >> (32 - b) : 0));
    }
    a->n = n;
    while (a->n && !a->v[a->n - 1]) a->n--;
}
static int compare(const struct grand *a, const struct grand *b)
{
    if (a->n != b->n) return a->n < b->n ? -1 : 1;
    for (int i = a->n - 1; i >= 0; i--) if (a->v[i] != b->v[i]) return a->v[i] < b->v[i] ? -1 : 1;
    return 0;
}
static void retire(struct grand *a, const struct grand *b)
{
    long long r = 0;
    for (int i = 0; i < a->n; i++) {
        r += (long long)a->v[i] - (i < b->n ? b->v[i] : 0);
        a->v[i] = (unsigned)r; r >>= 32;
    }
    while (a->n && !a->v[a->n - 1]) a->n--;
}
struct format { int p, emin, emax; };                 /* bits de mantisse, exposants du bit de poids fort */
static const struct format formats[] = { { 24, -126, 127 }, { 53, -1022, 1023 }, { 64, -16382, 16383 } };
/* arrondit num/den * 2^e2 au format voulu (den non nul) */
static long double arrondi_fraction(struct grand *num, struct grand *den, int e2, int neg, const struct format *f)
{
    int k = f->p - (bits_de(num) - bits_de(den));          /* quotient de num*2^k/den sur p ou p+1 bits */
    int mini = f->emin - (f->p - 1) - e2;                   /* poids minimal du dernier bit : sous-normaux */
    if (-k < mini) k = -mini;
    if (k > 0) decale(num, k); else decale(den, -k);
    for (;;) {                                              /* le quotient doit tenir sur p bits */
        decale(den, f->p);
        int trop = compare(num, den) >= 0;
        struct grand *g = den; int s = f->p;                /* revenir : decalage a droite exact */
        for (int i = 0; i < g->n; i++) {
            int j = i + s / 32, b = s % 32;
            unsigned bas = j < g->n ? g->v[j] : 0, haut = j + 1 < g->n ? g->v[j + 1] : 0;
            g->v[i] = b ? bas >> b | haut << (32 - b) : bas;
        }
        while (g->n && !g->v[g->n - 1]) g->n--;
        if (!trop) break;
        decale(den, 1); k--;
    }
    u64_ q = 0;
    static struct grand t;
    for (int i = f->p - 1; i >= 0; i--) {
        t = *den; decale(&t, i);
        if (compare(num, &t) >= 0) retire(num, &t), q |= 1ULL << i;
    }
    int inexact = num->n != 0, cote = 0;
    if (inexact) { t = *num; decale(&t, 1); cote = compare(&t, den); }
    int mode = mode_arrondi();
    int monte = !inexact ? 0 : mode == 0 ? cote > 0 || (!cote && (q & 1)) : mode == 1 ? neg : mode == 2 ? !neg : 0;
    int e = -k + e2;                                        /* exposant du dernier bit */
    if (monte) {
        u64_ lim = f->p == 64 ? ~0ULL : (1ULL << f->p) - 1;
        if (q == lim) { q = 1ULL << (f->p - 1); e++; } else q++;
    }
    if (!q) { errno = ERANGE; return 0; }
    int fort = e + 63 - __builtin_clzll(q);
    if (fort > f->emax) {
        errno = ERANGE;
        if (mode == 3 || (mode == 1 && !neg) || (mode == 2 && neg)) return compose(f->p == 64 ? ~0ULL : (1ULL << f->p) - 1, f->emax - f->p + 1);
        return __builtin_infl();
    }
    if (inexact && fort < f->emin) errno = ERANGE;
    return compose(q, e);
}
