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

/* ---------- analyse : un arbre par instruction ---------- */
enum { BN_NOMBRE, BN_CHAINE, BN_VAR, BN_CASE, BN_SPECIAL, BN_APPEL, BN_FONCTION, BN_BINAIRE, BN_MOINS, BN_NON, BN_ET, BN_OU,
       BN_AFFECTE, BN_AVANT, BN_APRES, BN_EXPR, BN_BLOC, BN_SI, BN_TANT, BN_POUR, BN_BREAK, BN_CONTINUE, BN_RETOUR, BN_QUIT, BN_HALT, BN_VIDE };
struct bn { int genre, op, nom; char *texte; struct bn *a, *b, *c, *d, *suite; };
/* variables, tableaux et fonctions sont designes par une lettre minuscule, ou un nom plus long */
struct bt { nb **v; int n; };
static struct bsym { char *nom; nb *v; struct bt t; struct bn *corps, *params, *autos; } *bsyms;
static int bnsym, bcapsym;
static int bc_symbole(const char *n)
{
    for (int i = 0; i < bnsym; i++) if (!strcmp(bsyms[i].nom, n)) return i;
    if (bnsym == bcapsym) bsyms = realloc(bsyms, (bcapsym = bcapsym * 2 + 32) * sizeof *bsyms);
    memset(&bsyms[bnsym], 0, sizeof *bsyms);
    bsyms[bnsym].nom = strdup(n); bsyms[bnsym].v = bc_petit(0);
    return bnsym++;
}
static struct bn *bc_noeud(int genre, struct bn *a, struct bn *b)
{
    struct bn *n = calloc(1, sizeof *n);
    if (!n) exit(1);
    n->genre = genre; n->a = a; n->b = b;
    return n;
}
/* lexeur */
enum { BL_FIN, BL_LIGNE, BL_NOMBRE, BL_NOM, BL_CHAINE, BL_OP };
static FILE *bc_f; static int bc_lu = -2, bl, bl_n; static char bl_t[2048];
static char **bc_fichiers; static int bc_nf, bc_if;
static int bc_car(void)
{
    if (bc_lu != -2) { int c = bc_lu; bc_lu = -2; return c; }
    for (;;) {
        if (!bc_f) return EOF;
        int c = fgetc(bc_f);
        if (c != EOF) return c;
        if (bc_f == stdin) return EOF;
        fclose(bc_f);
        bc_f = NULL;
        while (!bc_f && bc_if < bc_nf) { if (!(bc_f = fopen(bc_fichiers[bc_if], "r"))) echec(bc_fichiers[bc_if]); bc_if++; }
        if (!bc_f) bc_f = stdin;
        return '\n';
    }
}
static void bc_suivant(void)
{
    int c;
    bl_n = 0;
    for (;;) {
        c = bc_car();
        if (c == ' ' || c == '\t' || c == '\r') continue;
        if (c == '\\') { int d = bc_car(); if (d == '\n') continue; bc_lu = d; }
        if (c == '#') { while (c != '\n' && c != EOF) c = bc_car(); }
        if (c == '/') {
            int d = bc_car();
            if (d == '*') {
                for (int p = 0; (d = bc_car()) != EOF && !(p == '*' && d == '/'); p = d) {}
                continue;
            }
            bc_lu = d;
        }
        break;
    }
    if (c == EOF) { bl = BL_FIN; return; }
    if (c == '\n') { bl = BL_LIGNE; return; }
    if (isdigit(c) || (c >= 'A' && c <= 'F') || c == '.') {
        while (isdigit(c) || (c >= 'A' && c <= 'F') || c == '.' || c == '\\') {
            if (c == '\\') { if ((c = bc_car()) != '\n') break; }
            else if (bl_n < (int)sizeof bl_t - 1) bl_t[bl_n++] = c;
            c = bc_car();
        }
        bc_lu = c; bl_t[bl_n] = 0; bl = BL_NOMBRE;
        return;
    }
    if (islower(c)) {
        while (islower(c) || isdigit(c) || c == '_') { if (bl_n < 64) bl_t[bl_n++] = c; c = bc_car(); }
        bc_lu = c; bl_t[bl_n] = 0; bl = BL_NOM;
        return;
    }
    if (c == '"') {
        while ((c = bc_car()) != '"' && c != EOF) if (bl_n < (int)sizeof bl_t - 1) bl_t[bl_n++] = c;
        bl_t[bl_n] = 0; bl = BL_CHAINE;
        return;
    }
    bl_t[0] = c; bl_n = 1;
    int d = bc_car();
    if ((d == '=' && strchr("=<>!+-*/%^", c)) || (d == c && strchr("+-&|", c))) bl_t[bl_n++] = d; else bc_lu = d;
    bl_t[bl_n] = 0; bl = BL_OP;
}
static int bc_est(const char *s) { return (bl == BL_OP || bl == BL_NOM) && !strcmp(bl_t, s); }
static int bc_prend(const char *s) { if (!bc_est(s)) return 0; bc_suivant(); return 1; }
static void bc_attend(const char *s) { if (!bc_prend(s)) bc_erreur("erreur de syntaxe"); }
static struct bn *bc_expr(int niveau);
static int bc_modifiable(const struct bn *n) { return n->genre == BN_VAR || n->genre == BN_CASE || n->genre == BN_SPECIAL; }
static struct bn *bc_primaire(void)
{
    struct bn *n;
    if (bc_faute) return bc_noeud(BN_VIDE, 0, 0);
    if (bl == BL_NOMBRE) { n = bc_noeud(BN_NOMBRE, 0, 0); n->texte = strdup(bl_t); bc_suivant(); return n; }
    if (bc_prend("(")) { n = bc_expr(0); bc_attend(")"); return n; }
    if (bc_prend("-")) return bc_noeud(BN_MOINS, bc_expr(6), 0);
    if (bc_prend("++") || bc_est("--")) {
        int op = bc_est("--") ? '-' : '+';
        if (op == '-') bc_suivant();
        n = bc_noeud(BN_AVANT, bc_primaire(), 0); n->op = op;
        if (!bc_modifiable(n->a)) bc_erreur("variable attendue");
        return n;
    }
    if (bl != BL_NOM) { bc_erreur("erreur de syntaxe"); return bc_noeud(BN_VIDE, 0, 0); }
    char nom[68]; strcpy(nom, bl_t); bc_suivant();
    if (!strcmp(nom, "scale") || !strcmp(nom, "ibase") || !strcmp(nom, "obase") || !strcmp(nom, "length") || !strcmp(nom, "sqrt")) {
        int special = !strcmp(nom, "ibase") ? 1 : !strcmp(nom, "obase") ? 2 : !strcmp(nom, "scale") && !bc_est("(") ? 0 : -1;
        if (special >= 0) { n = bc_noeud(BN_SPECIAL, 0, 0); n->op = special; }
        else { bc_attend("("); n = bc_noeud(BN_FONCTION, bc_expr(0), 0); n->op = nom[1] == 'c' ? 's' : nom[0] == 'l' ? 'l' : 'r'; bc_attend(")"); return n; }
    } else if (bc_prend("(")) {
        n = bc_noeud(BN_APPEL, 0, 0); n->nom = bc_symbole(nom);
        struct bn **fin = &n->a;
        while (!bc_est(")") && !bc_faute) {
            struct bn *x;
            /* un tableau passe en argument s'ecrit nom[] */
            x = bc_expr(0);
            *fin = bc_noeud(BN_EXPR, x, 0); fin = &(*fin)->suite;
            if (!bc_prend(",")) break;
        }
        bc_attend(")");
        return n;
    } else if (bc_prend("[")) {
        if (bc_prend("]")) { n = bc_noeud(BN_CASE, 0, 0); n->nom = bc_symbole(nom); return n; }
        n = bc_noeud(BN_CASE, bc_expr(0), 0); n->nom = bc_symbole(nom); bc_attend("]");
    } else { n = bc_noeud(BN_VAR, 0, 0); n->nom = bc_symbole(nom); }
    if (bc_est("++") || bc_est("--")) {
        struct bn *x = bc_noeud(BN_APRES, n, 0); x->op = bl_t[0]; bc_suivant();
        return x;
    }
    return n;
}
/* priorites : || 1, && 2, ! 3, comparaisons 4, affectations 5, + - 6, * / % 7, ^ 8 */
static struct bn *bc_expr(int niveau)
{
    struct bn *g;
    if (bc_prend("!")) g = bc_noeud(BN_NON, bc_expr(3), 0);
    else g = bc_primaire();
    for (;;) {
        if (bl != BL_OP || bc_faute) return g;
        static const struct { const char *s; int p, op; } t[] = {
            { "||", 1, 0 }, { "&&", 2, 0 }, { "==", 3, 'e' }, { "!=", 3, 'n' }, { "<=", 3, 'i' }, { ">=", 3, 's' }, { "<", 3, '<' }, { ">", 3, '>' },
            { "=", 4, 0 }, { "+=", 4, '+' }, { "-=", 4, '-' }, { "*=", 4, '*' }, { "/=", 4, '/' }, { "%=", 4, '%' }, { "^=", 4, '^' },
            { "+", 5, '+' }, { "-", 5, '-' }, { "*", 6, '*' }, { "/", 6, '/' }, { "%", 6, '%' }, { "^", 7, '^' } };
        int k = 0, nt = sizeof t / sizeof *t;
        while (k < nt && strcmp(bl_t, t[k].s)) k++;
        if (k == nt) return g;
        int p = t[k].p;
        if (p == 4) {
            if (!bc_modifiable(g)) return g;
            bc_suivant();
            struct bn *n = bc_noeud(BN_AFFECTE, g, bc_expr(4)); n->op = t[k].op; g = n;
            continue;
        }
        if (p < niveau) return g;
        bc_suivant();
        struct bn *d = bc_expr(p == 7 ? p : p + 1);
        g = bc_noeud(p == 1 ? BN_OU : p == 2 ? BN_ET : BN_BINAIRE, g, d); g->op = t[k].op;
    }
}
static struct bn *bc_instruction(void);
static struct bn *bc_bloc(void)               /* apres { */
{
    struct bn *n = bc_noeud(BN_BLOC, 0, 0), **fin = &n->a;
    while (!bc_faute) {
        while (bc_prend(";") || (bl == BL_LIGNE && (bc_suivant(), 1))) {}
        if (bc_prend("}")) return n;
        if (bl == BL_FIN) { bc_erreur("} manquante"); break; }
        *fin = bc_instruction(); fin = &(*fin)->suite;
    }
    return n;
}
static void bc_lignes(void) { while (bl == BL_LIGNE) bc_suivant(); }
static struct bn *bc_instruction(void)
{
    struct bn *n;
    if (bl == BL_CHAINE) { n = bc_noeud(BN_CHAINE, 0, 0); n->texte = strdup(bl_t); bc_suivant(); return n; }
    if (bc_prend("{")) return bc_bloc();
    if (bc_prend("if")) {
        bc_attend("("); n = bc_noeud(BN_SI, bc_expr(0), 0); bc_attend(")");
        bc_lignes(); n->b = bc_instruction();
        if (bc_prend("else")) { bc_lignes(); n->c = bc_instruction(); }
        return n;
    }
    if (bc_prend("while")) {
        bc_attend("("); n = bc_noeud(BN_TANT, bc_expr(0), 0); bc_attend(")");
        bc_lignes(); n->b = bc_instruction();
        return n;
    }
    if (bc_prend("for")) {
        bc_attend("("); n = bc_noeud(BN_POUR, 0, 0);
        n->a = bc_expr(0); bc_attend(";"); n->c = bc_expr(0); bc_attend(";"); n->d = bc_expr(0); bc_attend(")");
        bc_lignes(); n->b = bc_instruction();
        return n;
    }
    if (bc_prend("break")) return bc_noeud(BN_BREAK, 0, 0);
    if (bc_prend("continue")) return bc_noeud(BN_CONTINUE, 0, 0);
    if (bc_prend("quit")) return bc_noeud(BN_QUIT, 0, 0);
    if (bc_prend("halt")) return bc_noeud(BN_HALT, 0, 0);
    if (bc_prend("return")) {
        n = bc_noeud(BN_RETOUR, 0, 0);
        if (bl != BL_LIGNE && bl != BL_FIN && !bc_est(";") && !bc_est("}")) n->a = bc_expr(0);
        return n;
    }
    /* une expression entre parentheses est affichee meme si elle affecte */
    int parenthese = bc_est("(");
    struct bn *e = bc_expr(0);
    n = bc_noeud(BN_EXPR, e, 0); n->op = e->genre != BN_AFFECTE || parenthese;
    return n;
}
static struct bn *bc_liste_noms(const char *fin)
{
    struct bn *tete = NULL, **q = &tete;
    while (bl == BL_NOM) {
        struct bn *n = bc_noeud(BN_VAR, 0, 0); n->nom = bc_symbole(bl_t); bc_suivant();
        if (bc_prend("[")) { bc_attend("]"); n->genre = BN_CASE; }
        *q = n; q = &n->suite;
        if (!bc_prend(",")) break;
    }
    if (fin) bc_attend(fin);
    return tete;
}
static void bc_definit(void)
{
    if (bl != BL_NOM) { bc_erreur("nom de fonction attendu"); return; }
    int f = bc_symbole(bl_t); bc_suivant();
    bc_attend("(");
    struct bn *params = bc_liste_noms(")"), *autos = NULL;
    bc_lignes(); bc_attend("{"); bc_lignes();
    if (bc_prend("auto")) autos = bc_liste_noms(NULL);
    struct bn *corps = bc_bloc();
    if (!bc_faute) bsyms[f].params = params, bsyms[f].autos = autos, bsyms[f].corps = corps;
}

/* ---------- execution ---------- */
static nb *bc_valeur; static int bc_prof;
static nb *bc_eval(struct bn *n);
static int bc_execute(struct bn *n);
static nb **bc_case(struct bn *n)
{
    nb *i = n->a ? bc_eval(n->a) : bc_petit(0);
    long k = bc_long(i); free(i);
    if (k < 0 || k >= 65536) { bc_erreur("indice hors limites"); k = 0; }
    struct bt *t = &bsyms[n->nom].t;
    if (k >= t->n) {
        t->v = realloc(t->v, (k + 16) * sizeof *t->v);
        for (long j = t->n; j < k + 16; j++) t->v[j] = bc_petit(0);
        t->n = k + 16;
    }
    return &t->v[k];
}
static nb *bc_lis_var(struct bn *n, nb **emplacement)
{
    if (n->genre == BN_SPECIAL) return bc_petit(n->op == 1 ? bc_ibase : n->op == 2 ? bc_obase : bc_ech);
    return bc_copie(n->genre == BN_VAR ? bsyms[n->nom].v : *emplacement);
}
static void bc_pose(struct bn *n, nb **emplacement, const nb *v)
{
    if (n->genre == BN_SPECIAL) {
        long x = bc_long(v);
        if (n->op == 1) bc_ibase = x < 2 ? 2 : x > 16 ? 16 : x;
        else if (n->op == 2) bc_obase = x < 2 ? 2 : x > 99 ? 99 : x;
        else bc_ech = x < 0 ? 0 : x > 99 ? 99 : x;
        return;
    }
    if (n->genre == BN_VAR) emplacement = &bsyms[n->nom].v;
    free(*emplacement); *emplacement = bc_copie(v);
}
static nb *bc_calcule(int op, const nb *a, const nb *b)
{
    switch (op) {
    case '+': return bc_somme(a, b, 0);
    case '-': return bc_somme(a, b, 1);
    case '*': return bc_mul(a, b);
    case '/': return bc_div(a, b, bc_ech);
    case '%': return bc_mod(a, b);
    case '^': return bc_puissance(a, b);
    }
    int c = bc_compare(a, b);
    return bc_petit(op == 'e' ? c == 0 : op == 'n' ? c != 0 : op == 'i' ? c <= 0 : op == 's' ? c >= 0 : op == '<' ? c < 0 : c > 0);
}
static nb *bc_appel(struct bn *n)
{
    struct bsym *f = &bsyms[n->nom];
    if (!f->corps) { bc_erreur("fonction non definie"); return bc_petit(0); }
    if (bc_prof >= 64) { bc_erreur("recursion trop profonde"); return bc_petit(0); }
    struct { int s, tableau; nb *v; struct bt t; } pile[32], neuf[32]; int np = 0;
    struct bn *p = f->params, *a = n->a, *corps = f->corps, *autos = f->autos;
    /* les arguments sont calcules avant de masquer quoi que ce soit */
    for (; p && a && np < 32; p = p->suite, a = a->suite, np++) {
        neuf[np].s = p->nom; neuf[np].tableau = p->genre == BN_CASE; neuf[np].v = NULL; neuf[np].t = (struct bt){ 0 };
        if (neuf[np].tableau) {
            if (a->a->genre != BN_CASE) { bc_erreur("tableau attendu"); break; }
            struct bt *src = &bsyms[a->a->nom].t;
            neuf[np].t.n = src->n; neuf[np].t.v = malloc((src->n + 1) * sizeof(nb *));
            for (int i = 0; i < src->n; i++) neuf[np].t.v[i] = bc_copie(src->v[i]);
        } else neuf[np].v = bc_eval(a->a);
    }
    if (!bc_faute && (p || a)) bc_erreur("nombre d'arguments incorrect");
    for (p = autos; p && np < 32; p = p->suite, np++) {
        neuf[np].s = p->nom; neuf[np].tableau = p->genre == BN_CASE; neuf[np].v = neuf[np].tableau ? NULL : bc_petit(0); neuf[np].t = (struct bt){ 0 };
    }
    if (bc_faute) return bc_petit(0);
    for (int i = 0; i < np; i++) {
        struct bsym *s = &bsyms[neuf[i].s];
        pile[i].s = neuf[i].s; pile[i].tableau = neuf[i].tableau;
        if (neuf[i].tableau) pile[i].t = s->t, s->t = neuf[i].t;
        else pile[i].v = s->v, s->v = neuf[i].v;
    }
    bc_prof++;
    int r = bc_execute(corps);
    bc_prof--;
    nb *v = r == 3 && bc_valeur ? bc_valeur : bc_petit(0);
    bc_valeur = NULL;
    while (np--) {
        struct bsym *s = &bsyms[pile[np].s];
        if (pile[np].tableau) { for (int i = 0; i < s->t.n; i++) free(s->t.v[i]); free(s->t.v); s->t = pile[np].t; }
        else free(s->v), s->v = pile[np].v;
    }
    return v;
}
static nb *bc_eval(struct bn *n)
{
    if (bc_faute) return bc_petit(0);
    switch (n->genre) {
    case BN_NOMBRE: return bc_lit_nombre(n->texte);
    case BN_VAR: case BN_SPECIAL: return bc_lis_var(n, NULL);
    case BN_CASE: return bc_copie(*bc_case(n));
    case BN_APPEL: return bc_appel(n);
    case BN_FONCTION: {
        nb *a = bc_eval(n->a), *r;
        if (n->op == 'r') r = bc_racine(a);
        else if (n->op == 's') r = bc_petit(a->ech);
        else {
            int k = a->len; while (k > 0 && !a->d[k - 1]) k--;
            r = bc_petit(k > a->ech ? k : a->ech ? a->ech : 1);
        }
        free(a);
        return r;
    }
    case BN_MOINS: { nb *a = bc_eval(n->a); a->neg = !a->neg && !bc_nul(a); return a; }
    case BN_NON: { nb *a = bc_eval(n->a), *r = bc_petit(bc_nul(a)); free(a); return r; }
    case BN_ET: case BN_OU: {
        nb *a = bc_eval(n->a); int v = !bc_nul(a); free(a);
        if (v == (n->genre == BN_ET)) { a = bc_eval(n->b); v = !bc_nul(a); free(a); }
        return bc_petit(v);
    }
    case BN_BINAIRE: {
        nb *a = bc_eval(n->a), *b = bc_eval(n->b), *r = bc_calcule(n->op, a, b);
        free(a); free(b);
        return r;
    }
    case BN_AFFECTE: {
        nb *v = bc_eval(n->b), **e = n->a->genre == BN_CASE ? bc_case(n->a) : NULL;
        if (n->op) { nb *a = bc_lis_var(n->a, e), *r = bc_calcule(n->op, a, v); free(a); free(v); v = r; }
        if (!bc_faute) bc_pose(n->a, e, v);
        return v;
    }
    case BN_AVANT: case BN_APRES: {
        nb **e = n->a->genre == BN_CASE ? bc_case(n->a) : NULL, *a = bc_lis_var(n->a, e), *un = bc_petit(1), *r = bc_somme(a, un, n->op == '-');
        bc_pose(n->a, e, r);
        free(un);
        if (n->genre == BN_AVANT) { free(a); return r; }
        free(r);
        return a;
    }
    }
    bc_erreur("expression attendue");
    return bc_petit(0);
}
static int bc_vrai(struct bn *n) { nb *a = bc_eval(n); int v = !bc_nul(a) && !bc_faute; free(a); return v; }
/* 0 continuer, 1 break, 2 continue, 3 return, 4 quit */
static int bc_execute(struct bn *n)
{
    if (bc_faute) return 0;
    int r;
    switch (n->genre) {
    case BN_CHAINE: for (char *p = n->texte; *p; p++) { putchar(*p); bc_col = *p == '\n' ? 0 : bc_col + 1; } return 0;
    case BN_EXPR: {
        nb *v = bc_eval(n->a);
        if (n->op && !bc_faute) { bc_ecrit(v); putchar('\n'); bc_col = 0; }
        free(v);
        return 0;
    }
    case BN_BLOC: for (struct bn *i = n->a; i; i = i->suite) if ((r = bc_execute(i)) || bc_faute) return r; return 0;
    case BN_SI: return bc_vrai(n->a) ? bc_execute(n->b) : n->c ? bc_execute(n->c) : 0;
    case BN_TANT: while (bc_vrai(n->a)) { r = bc_execute(n->b); if (r == 1) break; if (r >= 3) return r; } return 0;
    case BN_POUR:
        free(bc_eval(n->a));
        while (bc_vrai(n->c)) {
            r = bc_execute(n->b); if (r == 1) break; if (r >= 3) return r;
            free(bc_eval(n->d));
        }
        return 0;
    case BN_BREAK: return 1;
    case BN_CONTINUE: return 2;
    case BN_RETOUR: free(bc_valeur); bc_valeur = n->a ? bc_eval(n->a) : bc_petit(0); return 3;
    case BN_HALT: return 4;
    }
    return 0;
}
static int fait_bc(int ac, char **av)
{
    int i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        dprintf(2, "bc: %s non pris en charge (pas de bibliotheque mathematique)\n", av[i]);
        return 1;
    }
    bc_fichiers = av + i; bc_nf = ac - i;
    while (!bc_f && bc_if < bc_nf) { if (!(bc_f = fopen(bc_fichiers[bc_if], "r"))) echec(bc_fichiers[bc_if]); bc_if++; }
    if (!bc_f) bc_f = stdin;
    int tty = isatty(0);
    bc_suivant();
    while (bl != BL_FIN) {
        if (bl == BL_LIGNE || bc_est(";")) { bc_suivant(); continue; }
        if (bc_prend("define")) bc_definit();
        else {
            /* une ligne entiere est analysee puis executee ; quit agit des sa lecture */
            struct bn *bloc = bc_noeud(BN_BLOC, 0, 0), **fin = &bloc->a; int quitte = 0;
            while (!bc_faute) {
                *fin = bc_instruction();
                if ((*fin)->genre == BN_QUIT) quitte = 1;
                fin = &(*fin)->suite;
                if (!bc_prend(";") || bl == BL_LIGNE || bl == BL_FIN) break;
            }
            if (!bc_faute && bl != BL_LIGNE && bl != BL_FIN) bc_erreur("erreur de syntaxe");
            if (quitte) break;
            if (!bc_faute && bc_execute(bloc) == 4) break;
        }
        fflush(stdout);
        if (bc_faute) {
            if (!tty) return 1;
            bc_faute = 0;
            while (bl != BL_LIGNE && bl != BL_FIN) bc_suivant();
            bc_faute = 0;
        }
    }
    fflush(stdout);
    return bc_faute || erreur;
}
