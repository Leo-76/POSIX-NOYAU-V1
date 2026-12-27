/* bc : calculatrice en precision arbitraire. Pas de bibliotheque mathematique (-l). */

/* nombre : l'entier d[0..len[ (chiffres decimaux, poids faible d'abord) divise par 10^ech */
typedef struct { int neg, ech, len; unsigned char d[]; } nb;
#define BC_CHIFFRES 20000
static int bc_ech, bc_ibase = 10, bc_obase = 10, bc_col, bc_faute;
static void bc_erreur(const char *m) { if (!bc_faute) dprintf(2, "bc: %s\n", m); bc_faute = 1; }
static nb *bc_neuf(int len, int ech)
{
    if (len < ech) len = ech;
    if (len < 1) len = 1;
    nb *n = calloc(1, sizeof *n + len);
    if (!n) { dprintf(2, "bc: memoire epuisee\n"); exit(1); }
    n->len = len; n->ech = ech;
    return n;
}
static int bc_nul(const nb *a) { for (int i = 0; i < a->len; i++) if (a->d[i]) return 0; return 1; }
static nb *bc_taille(nb *a)
{
    while (a->len > 1 && a->len > a->ech && !a->d[a->len - 1]) a->len--;
    if (bc_nul(a)) a->neg = 0;
    return a;
}
static nb *bc_copie(const nb *a) { nb *n = bc_neuf(a->len, a->ech); memcpy(n->d, a->d, a->len); n->neg = a->neg; return n; }
static nb *bc_petit(long v)
{
    nb *n = bc_neuf(24, 0); n->neg = v < 0;
    unsigned long u = v < 0 ? -(unsigned long)v : (unsigned long)v;
    for (int i = 0; u; u /= 10) n->d[i++] = u % 10;
    return bc_taille(n);
}
/* meme valeur avec e decimales (troncature si e est plus petit) */
static nb *bc_echelle(const nb *a, int e)
{
    int dec = e - a->ech;
    nb *n = bc_neuf(a->len + dec, e); n->neg = a->neg;
    for (int i = 0; i < n->len; i++) { int j = i - dec; n->d[i] = j >= 0 && j < a->len ? a->d[j] : 0; }
    return bc_taille(n);
}
static long bc_long(const nb *a)
{
    long v = 0;
    for (int i = a->len - 1; i >= a->ech; i--) { v = v * 10 + a->d[i]; if (v > 1000000000) { v = 1000000000; break; } }
    return a->neg ? -v : v;
}
static int bc_cmp_abs(const nb *a, const nb *b)       /* meme echelle */
{
    for (int i = (a->len > b->len ? a->len : b->len) - 1; i >= 0; i--) {
        int x = i < a->len ? a->d[i] : 0, y = i < b->len ? b->d[i] : 0;
        if (x != y) return x - y;
    }
    return 0;
}
static nb *bc_somme(const nb *a, const nb *b, int oppose)
{
    int e = a->ech > b->ech ? a->ech : b->ech, bneg = b->neg ^ oppose;
    nb *x = bc_echelle(a, e), *y = bc_echelle(b, e);
    int len = (x->len > y->len ? x->len : y->len) + 1;
    nb *r = bc_neuf(len, e);
    if (a->neg == bneg) {
        int c = 0;
        for (int i = 0; i < len; i++) {
            c += (i < x->len ? x->d[i] : 0) + (i < y->len ? y->d[i] : 0);
            r->d[i] = c % 10; c /= 10;
        }
        r->neg = a->neg;
    } else {
        int s = bc_cmp_abs(x, y), c = 0;
        nb *g = s >= 0 ? x : y, *p = s >= 0 ? y : x;
        for (int i = 0; i < len; i++) {
            c += (i < g->len ? g->d[i] : 0) - (i < p->len ? p->d[i] : 0);
            r->d[i] = c < 0 ? c + 10 : c; c = c < 0 ? -1 : 0;
        }
        r->neg = s >= 0 ? a->neg : bneg;
    }
    free(x); free(y);
    return bc_taille(r);
}
static int bc_compare(const nb *a, const nb *b)
{
    nb *d = bc_somme(a, b, 1);
    int r = bc_nul(d) ? 0 : d->neg ? -1 : 1;
    free(d);
    return r;
}
static nb *bc_mul_exact(const nb *a, const nb *b)
{
    int len = a->len + b->len;
    if (len > BC_CHIFFRES) { bc_erreur("nombre trop grand"); return bc_petit(0); }
    int *t = calloc(len + 1, sizeof *t);
    for (int i = 0; i < a->len; i++) if (a->d[i]) for (int j = 0; j < b->len; j++) t[i + j] += a->d[i] * b->d[j];
    nb *r = bc_neuf(len, a->ech + b->ech);
    for (int i = 0, c = 0; i < r->len; i++) { c += i < len ? t[i] : 0; r->d[i] = c % 10; c /= 10; }
    r->neg = a->neg ^ b->neg;
    free(t);
    return bc_taille(r);
}
static nb *bc_mul(const nb *a, const nb *b)
{
    nb *r = bc_mul_exact(a, b);
    int m = a->ech > b->ech ? a->ech : b->ech; if (bc_ech > m) m = bc_ech;
    if (r->ech > m) { nb *t = bc_echelle(r, m); free(r); r = t; }
    return r;
}
static nb *bc_div(const nb *a, const nb *b, int e)
{
    if (bc_nul(b)) { bc_erreur("division par zero"); return bc_petit(0); }
    /* quotient entier de |a| * 10^(e + ech(b) - ech(a)) par |b| */
    int dec = e + b->ech - a->ech, len = a->len + (dec > 0 ? dec : 0);
    if (len > BC_CHIFFRES) { bc_erreur("nombre trop grand"); return bc_petit(0); }
    nb *q = bc_neuf(len, e), *reste = bc_neuf(b->len + 1, 0);
    for (int i = len - 1; i >= 0; i--) {
        int j = i - dec, c = j >= 0 && j < a->len ? a->d[j] : 0;
        memmove(reste->d + 1, reste->d, reste->len - 1); reste->d[0] = c;
        int k = 0;
        for (;;) {
            int s = 0;
            for (int m = reste->len - 1; m >= 0 && !s; m--) s = reste->d[m] - (m < b->len ? b->d[m] : 0);
            if (s < 0) break;
            for (int m = 0, r = 0; m < reste->len; m++) {
                r += reste->d[m] - (m < b->len ? b->d[m] : 0);
                reste->d[m] = r < 0 ? r + 10 : r; r = r < 0 ? -1 : 0;
            }
            k++;
        }
        if (i < q->len) q->d[i] = k;
    }
    q->neg = a->neg ^ b->neg;
    free(reste);
    return bc_taille(q);
}
static nb *bc_mod(const nb *a, const nb *b)
{
    int e = a->ech > b->ech + bc_ech ? a->ech : b->ech + bc_ech;
    nb *q = bc_div(a, b, bc_ech), *p = bc_mul_exact(q, b), *r = bc_somme(a, p, 1), *t = bc_echelle(r, e);
    free(q); free(p); free(r);
    return t;
}
static nb *bc_puissance(const nb *a, const nb *b)
{
    for (int i = 0; i < b->ech; i++) if (b->d[i]) { bc_erreur("exposant non entier"); return bc_petit(0); }
    long n = bc_long(b), k = n < 0 ? -n : n;
    if (k > 100000) { bc_erreur("exposant trop grand"); return bc_petit(0); }
    int plafond = bc_ech > a->ech ? bc_ech : a->ech;
    long voulu = (long)a->ech * k < plafond ? (long)a->ech * k : plafond;
    nb *r = bc_petit(1), *x = bc_copie(a);
    for (; k && !bc_faute; k >>= 1) {
        if (k & 1) { nb *t = bc_mul_exact(r, x); free(r); r = t; }
        if (k > 1) { nb *t = bc_mul_exact(x, x); free(x); x = t; }
    }
    free(x);
    nb *fin;
    if (n < 0) { nb *un = bc_petit(1); fin = bc_div(un, r, bc_ech); free(un); }
    else fin = bc_echelle(r, voulu);
    free(r);
    return fin;
}
static nb *bc_racine(const nb *a)
{
    if (a->neg) { bc_erreur("racine d'un nombre negatif"); return bc_petit(0); }
    int e = bc_ech > a->ech ? bc_ech : a->ech;
    if (bc_nul(a)) return bc_petit(0);
    /* Newton, en decroissant depuis une puissance de dix trop grande */
    int m = a->len - a->ech; m = m > 0 ? (m + 1) / 2 : 0;
    nb *x = bc_neuf(m + 2, 0); x->d[m + 1] = 1;
    nb *deux = bc_petit(2), *r = bc_echelle(x, e + 1); free(x);
    for (int tour = 0; tour < 1000 && !bc_faute; tour++) {
        nb *q = bc_div(a, r, e + 1), *s = bc_somme(r, q, 0), *n = bc_div(s, deux, e + 1);
        free(q); free(s);
        if (bc_compare(n, r) >= 0) { free(n); break; }
        free(r); r = n;
    }
    free(deux);
    nb *t = bc_echelle(r, e); free(r);
    return t;
}

/* ---------- entree et sortie dans une base ---------- */
static nb *bc_lit_nombre(const char *s)
{
    int n = strlen(s), seul = n == 1;
    nb *v = bc_petit(0), *base = bc_petit(bc_ibase);
    int decimales = 0, point = 0; nb *div = bc_petit(1);
    for (int i = 0; i < n && !bc_faute; i++) {
        if (s[i] == '.') { point = 1; continue; }
        int c = s[i] <= '9' ? s[i] - '0' : s[i] - 'A' + 10;
        if (!seul && c >= bc_ibase) c = bc_ibase - 1;
        nb *p = bc_mul_exact(v, base), *chiffre = bc_petit(c);
        free(v); v = bc_somme(p, chiffre, 0); free(p); free(chiffre);
        if (point) { decimales++; nb *t = bc_mul_exact(div, base); free(div); div = t; }
    }
    if (decimales) { nb *t = bc_div(v, div, decimales); free(v); v = t; }
    free(base); free(div);
    return v;
}
static void bc_c(char c)
{
    if (bc_col >= 68) { fputs("\\\n", stdout); bc_col = 0; }
    putchar(c); bc_col++;
}
static void bc_chiffre(int v, int base, int premier)
{
    if (base <= 16) { bc_c("0123456789ABCDEF"[v]); return; }
    int l = 1; for (int b = base - 1; b >= 10; b /= 10) l++;
    char t[16]; snprintf(t, sizeof t, "%0*d", l, v);
    if (!premier) bc_c(' ');
    for (char *p = t; *p; p++) bc_c(*p);
}
static void bc_ecrit(const nb *a)
{
    if (bc_nul(a)) { bc_c('0'); return; }
    if (a->neg) bc_c('-');
    if (bc_obase == 10) {
        for (int i = a->len - 1; i >= 0; i--) {
            if (i == a->ech - 1) bc_c('.');
            bc_c('0' + a->d[i]);
        }
        return;
    }
    nb *ent = bc_neuf(a->len - a->ech, 0), *frac = bc_neuf(a->ech, a->ech), *base = bc_petit(bc_obase);
    memcpy(ent->d, a->d + a->ech, a->len - a->ech); memcpy(frac->d, a->d, a->ech);
    bc_taille(ent);
    int *pile = NULL, n = 0, cap = 0;
    while (!bc_nul(ent)) {
        nb *q = bc_div(ent, base, 0), *p = bc_mul_exact(q, base), *r = bc_somme(ent, p, 1);
        if (n == cap) pile = realloc(pile, (cap = cap * 2 + 64) * sizeof *pile);
        pile[n++] = bc_long(r);
        free(p); free(r); free(ent); ent = q;
    }
    int premier = 1;
    while (n) bc_chiffre(pile[--n], bc_obase, premier), premier = 0;
    if (a->ech) {
        bc_c('.');
        /* autant de chiffres qu'il en faut pour la precision decimale de depart */
        nb *poids = bc_petit(1);
        for (premier = 1; poids->len <= a->ech && !bc_faute; premier = 0) {
            nb *p = bc_mul_exact(frac, base);
            int c = 0;
            for (int i = p->len - 1; i >= p->ech; i--) c = c * 10 + p->d[i];
            bc_chiffre(c, bc_obase, premier);
            for (int i = p->ech; i < p->len; i++) p->d[i] = 0;
            free(frac); frac = p;
            nb *t = bc_mul_exact(poids, base); free(poids); poids = t;
        }
        free(poids);
    }
    free(pile); free(ent); free(frac); free(base);
}
