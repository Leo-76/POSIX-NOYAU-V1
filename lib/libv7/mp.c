/* Entiers de taille quelconque, en base 10000 */
#include <mp.h>

#define BASE 10000

static void *donne(size_t n)
{
    void *p = calloc(n ? n : 1, 1);
    if (!p) { dprintf(2, "mp: plus de memoire\n"); exit(1); }
    return p;
}
static void range(MINT *m, unsigned short *v, int len, int signe)
{
    while (len && !v[len - 1]) len--;
    free(m->val);
    m->val = v; m->len = len; m->signe = len ? signe : 0;
}
MINT *itom(long n)
{
    MINT *m = donne(sizeof *m);
    unsigned long u = n < 0 ? -(unsigned long)n : (unsigned long)n;
    unsigned short *v = donne(6 * sizeof *v);
    int len = 0;
    for (; u; u /= BASE) v[len++] = u % BASE;
    range(m, v, len, n < 0);
    return m;
}
void mfree(MINT *m) { if (m) free(m->val), free(m); }
void mcopie(const MINT *a, MINT *b)
{
    if (a == b) return;
    unsigned short *v = donne(a->len * sizeof *v);
    memcpy(v, a->val, a->len * sizeof *v);
    range(b, v, a->len, a->signe);
}
MINT *stom(const char *s)
{
    int signe = *s == '-';
    s += signe;
    size_t n = strlen(s);
    if (!n) return NULL;
    for (size_t i = 0; i < n; i++) if (!isdigit((unsigned char)s[i])) return NULL;
    int len = (n + 3) / 4;
    unsigned short *v = donne(len * sizeof *v);
    for (size_t i = 0; i < n; i++) v[(n - 1 - i) / 4] = v[(n - 1 - i) / 4] * 10 + s[i] - '0';
    MINT *m = donne(sizeof *m);
    range(m, v, len, signe);
    return m;
}
char *mtos(const MINT *m)
{
    char *s = donne(m->len * 4 + 3), *p = s;
    if (!m->len) { strcpy(s, "0"); return s; }
    if (m->signe) *p++ = '-';
    p += sprintf(p, "%d", m->val[m->len - 1]);
    for (int i = m->len - 2; i >= 0; i--) p += sprintf(p, "%04d", m->val[i]);
    return s;
}
/* compare les valeurs absolues */
static int cmp_abs(const MINT *a, const MINT *b)
{
    if (a->len != b->len) return a->len < b->len ? -1 : 1;
    for (int i = a->len - 1; i >= 0; i--) if (a->val[i] != b->val[i]) return a->val[i] < b->val[i] ? -1 : 1;
    return 0;
}
int mcmp(const MINT *a, const MINT *b)
{
    if (a->signe != b->signe) return a->signe ? -1 : 1;
    return a->signe ? -cmp_abs(a, b) : cmp_abs(a, b);
}
static void somme(const MINT *a, const MINT *b, int bsigne, MINT *c)
{
    int len = (a->len > b->len ? a->len : b->len) + 1, signe = a->signe, r = 0;
    unsigned short *v = donne(len * sizeof *v);
    if (a->signe == bsigne) {
        for (int i = 0; i < len; i++) {
            int x = (i < a->len ? a->val[i] : 0) + (i < b->len ? b->val[i] : 0) + r;
            v[i] = x % BASE; r = x / BASE;
        }
    } else {
        const MINT *g = a, *p = b;
        if (cmp_abs(a, b) < 0) g = b, p = a, signe = bsigne;
        for (int i = 0; i < g->len; i++) {
            int x = g->val[i] - (i < p->len ? p->val[i] : 0) - r;
            r = x < 0;
            v[i] = x < 0 ? x + BASE : x;
        }
    }
    range(c, v, len, signe);
}
void madd(const MINT *a, const MINT *b, MINT *c) { somme(a, b, b->signe, c); }
void msub(const MINT *a, const MINT *b, MINT *c) { somme(a, b, b->len ? !b->signe : 0, c); }
void mult(const MINT *a, const MINT *b, MINT *c)
{
    int len = a->len + b->len;
    unsigned short *v = donne(len * sizeof *v);
    for (int i = 0; i < a->len; i++) {
        u64 r = 0;
        for (int j = 0; j < b->len || r; j++) {
            u64 x = v[i + j] + r + (j < b->len ? (u64)a->val[i] * b->val[j] : 0);
            v[i + j] = x % BASE; r = x / BASE;
        }
    }
    range(c, v, len, a->signe ^ b->signe);
}
void sdiv(const MINT *a, int n, MINT *q, int *r)
{
    int an = n < 0 ? -n : n, signe = a->signe;
    if (!an) { dprintf(2, "mp: division par zero\n"); exit(1); }
    unsigned short *v = donne(a->len * sizeof *v);
    long reste = 0;
    for (int i = a->len - 1; i >= 0; i--) {
        long x = reste * BASE + a->val[i];
        v[i] = x / an; reste = x % an;
    }
    range(q, v, a->len, signe ^ (n < 0));
    if (r) *r = signe ? -(int)reste : (int)reste;
}
void mdiv(const MINT *a, const MINT *b, MINT *q, MINT *r)
{
    if (!b->len) { dprintf(2, "mp: division par zero\n"); exit(1); }
    MINT d = { 0, NULL, 0 }, reste = { 0, NULL, 0 }, t = { 0, NULL, 0 };
    mcopie(b, &d); d.signe = 0;
    int qs = a->signe ^ b->signe, rs = a->signe, len = a->len;
    unsigned short *v = donne(len * sizeof *v);
    /* chiffre par chiffre : le quotient de chaque rang est trouve par dichotomie */
    for (int i = len - 1; i >= 0; i--) {
        unsigned short *w = donne((reste.len + 1) * sizeof *w);
        memcpy(w + 1, reste.val, reste.len * sizeof *w);
        w[0] = a->val[i];
        range(&reste, w, reste.len + 1, 0);
        int bas = 0, haut = BASE - 1;
        while (bas < haut) {
            int m = (bas + haut + 1) / 2;
            unsigned short un[1] = { m };
            MINT fois = { 1, un, 0 };
            mult(&d, &fois, &t);
            if (cmp_abs(&t, &reste) <= 0) bas = m; else haut = m - 1;
        }
        v[i] = bas;
        if (bas) {
            unsigned short un[1] = { bas };
            MINT fois = { 1, un, 0 };
            mult(&d, &fois, &t);
            msub(&reste, &t, &reste);
        }
    }
    if (q) range(q, v, len, qs); else free(v);
    if (r) { mcopie(&reste, r); if (r->len) r->signe = rs; }
    free(d.val); free(reste.val); free(t.val);
}
void gcd(const MINT *a, const MINT *b, MINT *c)
{
    MINT *x = itom(0), *y = itom(0), *r = itom(0);
    mcopie(a, x); mcopie(b, y); x->signe = y->signe = 0;
    while (y->len) { mdiv(x, y, NULL, r); mcopie(y, x); mcopie(r, y); }
    mcopie(x, c);
    mfree(x); mfree(y); mfree(r);
}
void mpow(const MINT *a, const MINT *b, const MINT *m, MINT *c)
{
    MINT *x = itom(1), *base = itom(0), *e = itom(0);
    mcopie(a, base); mcopie(b, e);
    while (e->len && !e->signe) {
        int impair;
        sdiv(e, 2, e, &impair);
        if (impair) { mult(x, base, x); if (m) mdiv(x, m, NULL, x); }
        if (e->len) { mult(base, base, base); if (m) mdiv(base, m, NULL, base); }
    }
    mcopie(x, c);
    mfree(x); mfree(base); mfree(e);
}
void rpow(const MINT *a, int n, MINT *c)
{
    MINT *b = itom(n);
    mpow(a, b, NULL, c);
    mfree(b);
}
void msqrt(const MINT *a, MINT *racine, MINT *reste)
{
    if (a->signe) { dprintf(2, "mp: racine d'un nombre negatif\n"); exit(1); }
    MINT *x = itom(0), *y = itom(0), *n = itom(0);
    mcopie(a, n);
    if (n->len) {
        /* Newton depuis une valeur trop grande : la suite decroit jusqu'a la racine entiere */
        int len = (n->len + 1) / 2 + 1;
        unsigned short *v = donne(len * sizeof *v);
        v[len - 1] = 1;
        range(x, v, len, 0);
        for (;;) {
            mdiv(n, x, y, NULL); madd(x, y, y); sdiv(y, 2, y, NULL);
            if (mcmp(y, x) >= 0) break;
            mcopie(y, x);
        }
    }
    if (reste) { mult(x, x, y); msub(n, y, reste); }
    mcopie(x, racine);
    mfree(x); mfree(y); mfree(n);
}
int min(MINT *m)
{
    char s[4096];
    int c, n = 0;
    while ((c = getchar()) != EOF && isspace(c)) { }
    if (c == '-') s[n++] = c, c = getchar();
    for (; c != EOF && isdigit(c) && n < (int)sizeof s - 1; c = getchar()) s[n++] = c;
    s[n] = 0;
    MINT *x = stom(s);
    if (!x) return EOF;
    mcopie(x, m);
    mfree(x);
    return 0;
}
void mout(const MINT *m)
{
    char *s = mtos(m);
    puts(s);
    free(s);
}
