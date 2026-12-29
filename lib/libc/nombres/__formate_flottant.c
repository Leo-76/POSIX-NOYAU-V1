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
        if (nh || diese) met(&s, __radix);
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
    if (apres || diese) met(&s, __radix);
    for (long i = 0; i < apres; i++) { long k = debut + i; met(&s, k >= 0 && k < n ? d[k] : '0'); }
    for (int i = 0; i < ne; i++) met(&s, ev[i]);
    champ(&s, larg, gauche, zero, signe, corps, 1);
    free(g);
    return s.n;
}
