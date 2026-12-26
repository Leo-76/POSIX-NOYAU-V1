/* conversions entre nombres a virgule et texte, exactes : arithmetique sur de grands entiers.
   Tout long double fini vaut m * 2^e, donc a un developpement decimal fini. */
#include <libc.h>
#include <wchar.h>

typedef unsigned long long u64_;
static int mode_arrondi(void)           /* 0 au plus pres, 1 vers le bas, 2 vers le haut, 3 vers zero */
{
    unsigned m;
    __asm__ volatile("stmxcsr %0" : "=m"(m));
    return (m >> 13) & 3;
}
/* v fini et non nul = *m * 2^*e, *m sur 64 bits */
static void eclate(long double v, u64_ *m, int *e)
{
    union { long double d; struct { u64_ m; unsigned short es; } b; } u = { v };
    int x = u.b.es & 0x7fff;
    *m = u.b.m; *e = (x ? x : 1) - 16383 - 63;
}
static long double compose(u64_ m, int e)    /* exact tant que le resultat est representable */
{
    long double r = (long double)m;
    __asm__("fildl %1; fxch; fscale; fstp %%st(1)" : "+t"(r) : "m"(e));
    return r;
}

/* ---------- ecriture ---------- */
struct sortie { char *d; size_t cap, n; };
static void met(struct sortie *s, char c) { if (s->n + 1 < s->cap) s->d[s->n] = c; s->n++; }
static void repete(struct sortie *s, char c, long k) { while (k-- > 0) met(s, c); }

#define MAXLIMBES 1400
#define MAXCHIFFRES (9 * MAXLIMBES)
/* chiffres decimaux de m*2^e : d[0..n[, le point etant apres les *point premiers */
static int decimales(u64_ m, int e, char *d, int *point, unsigned *g)
{
    int ng = 0;
    for (u64_ v = m; v; v /= 1000000000) g[ng++] = v % 1000000000;
    int fois = e >= 0 ? e : -e;
    while (fois) {
        int k = e >= 0 ? (fois > 29 ? 29 : fois) : (fois > 13 ? 13 : fois);
        u64_ f = 1, r = 0;
        for (int i = 0; i < k; i++) f *= e >= 0 ? 2 : 5;
        for (int i = 0; i < ng; i++) { r += g[i] * f; g[i] = r % 1000000000; r /= 1000000000; }
        while (r) g[ng++] = r % 1000000000, r /= 1000000000;
        fois -= k;
    }
    int n = 0;
    for (int i = ng - 1; i >= 0; i--) {
        unsigned v = g[i], p = 100000000;
        for (int k = 0; k < 9; k++, p /= 10) { int c = v / p % 10; if (n || c) d[n++] = '0' + c; }
    }
    *point = e >= 0 ? n : n + e;
    return n;
}
/* arrondit les chiffres a garder `garde` positions (peut etre <= 0) ; rend le nouveau nombre de chiffres */
static int arrondis(char *d, int n, long garde, int neg, int *point)
{
    if (garde >= n) return n;
    int mode = mode_arrondi(), reste = 0, premier = 0;
    if (garde >= 0) { premier = d[garde] - '0'; for (long i = garde + 1; i < n; i++) reste |= d[i] != '0'; }
    else reste = 1;                                     /* tout est au-dela : valeur non nulle */
    int monte = mode == 0 ? premier > 5 || (premier == 5 && (reste || (garde > 0 && (d[garde - 1] & 1))))
              : mode == 1 ? neg && (premier || reste) : mode == 2 ? !neg && (premier || reste) : 0;
    if (garde <= 0) {
        if (!monte) return 0;
        d[0] = '1'; *point += 1 - (int)garde;
        return 1;
    }
    n = (int)garde;
    if (monte) {
        int i = n - 1;
        while (i >= 0 && d[i] == '9') d[i--] = '0';
        if (i >= 0) d[i]++; else { d[0] = '1'; memset(d + 1, '0', n - 1); (*point)++; }
    }
    return n;
}
static void champ(struct sortie *s, int larg, int gauche, int zero, const char *signe, long corps, int apres)
{
    long vide = larg - corps - (long)strlen(signe);
    if (!apres) {
        if (!gauche && !zero) repete(s, ' ', vide);
        while (*signe) met(s, *signe++);
        if (!gauche && zero) repete(s, '0', vide);
    } else if (gauche) repete(s, ' ', vide);
}
/* %a %e %f %g ; renvoie la nouvelle longueur, comme vsnprintf */
size_t __formate_flottant(char *dest, size_t cap, size_t deja, long double v, int conv, int larg, int prec,
                          int gauche, int zero, int plus, int blanc, int diese, int longue)
{
    struct sortie s = { dest, cap, deja };
    int neg = __builtin_signbitl(v), maj = conv >= 'A' && conv <= 'Z', c = conv | 32;
    char signe[4] = { 0 };
    signe[0] = neg ? '-' : plus ? '+' : blanc ? ' ' : 0;
    if (__builtin_isnan(v) || __builtin_isinf(v)) {
        const char *t = __builtin_isnan(v) ? (maj ? "NAN" : "nan") : (maj ? "INF" : "inf");
        champ(&s, larg, gauche, 0, signe, 3, 0);
        for (int i = 0; i < 3; i++) met(&s, t[i]);
        champ(&s, larg, gauche, 0, signe, 3, 1);
        return s.n;
    }
    if (neg) v = -v;
    u64_ m = 0; int e = 0;
    if (v != 0) eclate(v, &m, &e);
    if (c == 'a') {
        const char *h = maj ? "0123456789ABCDEF" : "0123456789abcdef";
        int ex = 0, tete = 0; u64_ f = 0;       /* f : bits apres la virgule, cadres a gauche */
        if (m) {
            int z = __builtin_clzll(m);
            m <<= z; ex = e - z + 63; tete = 1; f = m << 1;
        }
        int nmax = longue ? 16 : 13;
        if (prec >= 0 && prec < nmax) {
            int bits = 4 * prec;
            u64_ garde = bits ? f >> (64 - bits) : 0, reste = f << bits;
            int mode = mode_arrondi(), impair = bits ? garde & 1 : tete & 1;
            int monte = mode == 0 ? reste > (1ULL << 63) || (reste == (1ULL << 63) && impair)
                      : mode == 1 ? neg && reste : mode == 2 ? !neg && reste : 0;
            if (monte && (!bits || ++garde >> bits)) tete++, garde = 0;
            f = bits ? garde << (64 - bits) : 0;
        }
        int nh = prec;
        if (nh < 0) { nh = 0; for (u64_ t = f; t; t <<= 4) nh++; }
        char ev[8]; int ne = snprintf(ev, sizeof ev, "%+d", ex);
        int k = (int)strlen(signe);
        signe[k++] = '0'; signe[k] = maj ? 'X' : 'x';
        long corps = 1 + (nh || diese ? 1 : 0) + nh + 1 + ne;
        champ(&s, larg, gauche, zero, signe, corps, 0);
        met(&s, h[tete]);
        if (nh || diese) met(&s, '.');
        for (int i = 0; i < nh; i++, f <<= 4) met(&s, h[f >> 60]);
        met(&s, maj ? 'P' : 'p');
        for (int i = 0; i < ne; i++) met(&s, ev[i]);
        champ(&s, larg, gauche, zero, signe, corps, 1);
        return s.n;
    }
    unsigned *g = malloc(MAXLIMBES * sizeof *g + MAXCHIFFRES);
    if (!g) return s.n;
    char *d = (char *)(g + MAXLIMBES);
    int point = 1, n = 0;
    if (m) n = decimales(m, e, d, &point, g);
    if (prec < 0) prec = 6;
    int exposant = c == 'e', sans_zeros = 0;
    if (c == 'g') {
        int p = prec ? prec : 1;
        if (n) n = arrondis(d, n, p, neg, &point);
        int x = n ? point - 1 : 0;
        exposant = !(x < p && x >= -4);
        prec = exposant ? p - 1 : p - 1 - x;
        sans_zeros = !diese;
    } else if (n) n = arrondis(d, n, exposant ? (long)prec + 1 : (long)point + prec, neg, &point);
    if (!n) point = 1;                              /* zero, ou arrondi a zero */
    int x = n ? point - 1 : 0;
    int avant = exposant ? 1 : point > 0 ? point : 1;      /* chiffres avant la virgule */
    int debut = exposant ? 1 : point;                      /* indice du premier chiffre apres la virgule */
    long apres = prec;
    if (sans_zeros) while (apres > 0) {
        long i = debut + apres - 1;
        if (i >= 0 && i < n && d[i] != '0') break;
        apres--;
    }
    char ev[12]; int ne = 0;
    if (exposant) ne = snprintf(ev, sizeof ev, "%c%+03d", maj ? 'E' : 'e', x);
    long corps = avant + (apres || diese ? 1 : 0) + apres + ne;
    champ(&s, larg, gauche, zero, signe, corps, 0);
    for (int i = 0; i < avant; i++) {
        int k = exposant ? i : point > 0 ? i : -1;
        met(&s, k >= 0 && k < n ? d[k] : '0');
    }
    if (apres || diese) met(&s, '.');
    for (long i = 0; i < apres; i++) { long k = debut + i; met(&s, k >= 0 && k < n ? d[k] : '0'); }
    for (int i = 0; i < ne; i++) met(&s, ev[i]);
    champ(&s, larg, gauche, zero, signe, corps, 1);
    free(g);
    return s.n;
}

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
static int commence(const char *s, const char *mot) { for (; *mot; s++, mot++) if ((*s | 32) != *mot) return 0; return 1; }
static long double lis(const char *s0, char **fin, int genre)
{
    const struct format *f = &formats[genre];
    const char *s = s0; int neg = 0;
    while (isspace(*s)) s++;
    if (*s == '+' || *s == '-') neg = *s++ == '-';
    long double r = 0;
    if (commence(s, "inf")) { s += commence(s, "infinity") ? 8 : 3; r = __builtin_infl(); goto rendu; }
    if (commence(s, "nan")) {
        s += 3;
        if (*s == '(') { const char *p = s + 1; while (isalnum(*p) || *p == '_') p++; if (*p == ')') s = p + 1; }
        r = __builtin_nanl(""); goto rendu;
    }
    int hexa = s[0] == '0' && (s[1] | 32) == 'x' && (isxdigit(s[2]) || (s[2] == '.' && isxdigit(s[3])));
    if (hexa) s += 2;
    static struct grand num, den;
    num.n = 0; den.n = 1; den.v[0] = 1;
    int point = 0, vus = 0, gardes = 0, colle = 0;
    long echelle = 0;                                       /* puissance de la base (10, ou 16 en hexa) */
    unsigned paquet = 0, poids = 1;
    int max = hexa ? 40 : 11600;
    for (;; s++) {
        if (*s == '.' && !point) { point = 1; continue; }
        if (!(hexa ? isxdigit(*s) : isdigit(*s))) break;
        int c = isdigit(*s) ? *s - '0' : (*s | 32) - 'a' + 10;
        vus = 1;
        if (point) echelle--;
        if (!gardes && !c) continue;
        if (gardes >= max) { echelle++; colle |= c != 0; continue; }
        gardes++;
        paquet = paquet * (hexa ? 16 : 10) + c; poids *= hexa ? 16 : 10;
        if (poids >= (hexa ? 1u << 24 : 100000000u)) mul_add(&num, poids, paquet), paquet = 0, poids = 1;
    }
    if (poids > 1) mul_add(&num, poids, paquet);
    if (!vus) { if (fin) *fin = (char *)s0; return 0; }
    if (colle) { mul_add(&num, hexa ? 16 : 10, 1); echelle--; gardes++; }
    long ex = 0;
    if ((*s | 32) == (hexa ? 'p' : 'e')) {
        const char *p = s + 1; int en = 0;
        if (*p == '+' || *p == '-') en = *p++ == '-';
        if (isdigit(*p)) {
            for (; isdigit(*p); p++) if (ex < 100000000) ex = ex * 10 + *p - '0';
            if (en) ex = -ex;
            s = p;
        }
    }
    if (!num.n) goto rendu;
    int e2 = 0;
    long total;                                             /* ordre de grandeur, pour borner le travail */
    if (hexa) {
        long b = 4 * echelle + ex;
        total = b + bits_de(&num);
        if (total > 17000) { errno = ERANGE; r = __builtin_infl(); goto rendu; }
        if (total < -17000) { errno = ERANGE; goto rendu; }
        e2 = (int)b;
    } else {
        long q = echelle + ex;
        total = q + gardes;
        if (total > 5000) { errno = ERANGE; r = __builtin_infl(); goto rendu; }
        if (total < -5000) { errno = ERANGE; goto rendu; }
        struct grand *g = q >= 0 ? &num : &den;
        for (long k = q >= 0 ? q : -q; k > 0; k -= 9) {
            unsigned p = 1;
            for (int i = 0; i < 9 && i < k; i++) p *= 10;
            mul_add(g, p, 0);
        }
    }
    r = arrondi_fraction(&num, &den, e2, neg, f);
rendu:
    if (fin) *fin = (char *)s;
    return neg ? -r : r;
}
static u32 verrou_lecture;      /* les grands entiers de travail sont partages */
static long double lis_seul(const char *s, char **fin, int genre)
{
    __verrou(&verrou_lecture);
    long double r = lis(s, fin, genre);
    __deverrou(&verrou_lecture);
    return r;
}
float strtof(const char *restrict s, char **restrict fin) { return (float)lis_seul(s, fin, 0); }
double strtod(const char *restrict s, char **restrict fin) { return (double)lis_seul(s, fin, 1); }
long double strtold(const char *restrict s, char **restrict fin) { return lis_seul(s, fin, 2); }
double atof(const char *s) { return strtod(s, NULL); }
double difftime(time_t a, time_t b) { return (double)((long double)a - (long double)b); }

/* caracteres larges : un octet par caractere dans la seule locale */
static long double lis_large(const wchar_t *s, wchar_t **fin, int genre)
{
    size_t n = 0;
    while (s[n] && s[n] < 256) n++;
    char *t = malloc(n + 1), *f;
    if (!t) { if (fin) *fin = (wchar_t *)s; return 0; }
    for (size_t i = 0; i <= n; i++) t[i] = i < n ? (char)s[i] : 0;
    long double r = lis_seul(t, &f, genre);
    if (fin) *fin = (wchar_t *)s + (f - t);
    free(t);
    return r;
}
float wcstof(const wchar_t *restrict s, wchar_t **restrict fin) { return (float)lis_large(s, fin, 0); }
double wcstod(const wchar_t *restrict s, wchar_t **restrict fin) { return (double)lis_large(s, fin, 1); }
long double wcstold(const wchar_t *restrict s, wchar_t **restrict fin) { return lis_large(s, fin, 2); }

/* ---------- fma : la somme exacte, puis un seul arrondi ---------- */
static long double fma_exact(long double x, long double y, long double z, int genre)
{
    if (x == 0 || y == 0 || z == 0 || !__builtin_isfinite(x) || !__builtin_isfinite(y) || !__builtin_isfinite(z)) return x * y + z;
    u64_ mx, my, mz; int ex, ey, ez;
    eclate(x, &mx, &ex); eclate(y, &my, &ey); eclate(z, &mz, &ez);
    int np = __builtin_signbitl(x) != __builtin_signbitl(y), nz = __builtin_signbitl(z) != 0;
    int ep = ex + ey, e = ep < ez ? ep : ez;
    static struct grand a, b, un;
    __verrou(&verrou_lecture);
    unsigned __int128 p = (unsigned __int128)mx * my;
    a.n = 4; for (int i = 0; i < 4; i++) a.v[i] = (unsigned)(p >> (32 * i));
    while (a.n && !a.v[a.n - 1]) a.n--;
    b.n = 2; b.v[0] = (unsigned)mz; b.v[1] = (unsigned)(mz >> 32);
    while (b.n && !b.v[b.n - 1]) b.n--;
    decale(&a, ep - e); decale(&b, ez - e);
    struct grand *gros = &a, *petit = &b; int neg = np;
    if (np == nz) {
        u64_ r = 0; int n = a.n > b.n ? a.n : b.n;
        for (int i = 0; i < n; i++) { r += (u64_)(i < a.n ? a.v[i] : 0) + (i < b.n ? b.v[i] : 0); a.v[i] = (unsigned)r; r >>= 32; }
        a.n = n; if (r) a.v[a.n++] = (unsigned)r;
    } else {
        if (compare(&a, &b) < 0) gros = &b, petit = &a, neg = nz;
        retire(gros, petit);
    }
    long double r;
    if (!gros->n) r = mode_arrondi() == 1 ? -0.0L : 0.0L;
    else {
        un.n = 1; un.v[0] = 1;
        r = arrondi_fraction(gros, &un, e, neg, &formats[genre]);
        if (neg) r = -r;
    }
    __deverrou(&verrou_lecture);
    return r;
}
float fmaf(float x, float y, float z) { return (float)fma_exact(x, y, z, 0); }
double fma(double x, double y, double z) { return (double)fma_exact(x, y, z, 1); }
long double fmal(long double x, long double y, long double z) { return fma_exact(x, y, z, 2); }
