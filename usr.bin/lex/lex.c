/* lex : d'une description par expressions regulieres a un analyseur en C */
#include <libc.h>
#include <posix.h>
#include <unistd.h>

static int ligne;
static void meurs(const char *fmt, const char *a)
{
    fprintf(stderr, "lex: ");
    if (ligne) fprintf(stderr, "ligne %d: ", ligne);
    fprintf(stderr, fmt, a);
    fputc('\n', stderr);
    exit(1);
}
static void *mem(void *p, size_t n) { if (!(p = realloc(p, n ? n : 1))) meurs("%s", "memoire insuffisante"); return p; }
static void *neuf(size_t n) { return memset(mem(NULL, n), 0, n); }
static char *copie(const char *s, size_t n) { char *d = mem(NULL, n + 1); memcpy(d, s, n); d[n] = 0; return d; }
typedef struct { char *p; size_t n, cap; } Texte;
static void ajoute(Texte *t, const char *s, size_t n)
{
    if (t->n + n + 1 > t->cap) t->p = mem(t->p, t->cap = (t->n + n) * 2 + 64);
    memcpy(t->p + t->n, s, n); t->n += n; t->p[t->n] = 0;
}
static void chaine(Texte *t, const char *s) { ajoute(t, s, strlen(s)); }

/* ---------- automate non deterministe ---------- */
typedef struct { unsigned char bits[32]; } Ensemble;
typedef struct { int genre; int a, b; Ensemble e; int regle; } Etat;       /* genre : 0 vide, 1 caracteres, 2 acceptation */
static Etat *nfa;
static int nn, capn;
static int etat(int genre)
{
    if (nn == capn) nfa = mem(nfa, (capn = capn * 2 + 256) * sizeof *nfa);
    memset(&nfa[nn], 0, sizeof *nfa);
    nfa[nn].genre = genre; nfa[nn].a = nfa[nn].b = -1;
    return nn++;
}
typedef struct { int e, s; } Frag;              /* entree et sortie (etat vide sans suite) */
static Frag vide(void) { int e = etat(0); return (Frag){ e, e }; }
static Frag caracteres(const Ensemble *x) { int e = etat(1), s = etat(0); nfa[e].e = *x; nfa[e].a = s; return (Frag){ e, s }; }
static Frag suite(Frag a, Frag b) { nfa[a.s].a = b.e; return (Frag){ a.e, b.s }; }
static Frag ou_(Frag a, Frag b) { int e = etat(0), s = etat(0); nfa[e].a = a.e; nfa[e].b = b.e; nfa[a.s].a = s; nfa[b.s].a = s; return (Frag){ e, s }; }
static Frag etoile(Frag a) { int e = etat(0), s = etat(0); nfa[e].a = a.e; nfa[e].b = s; nfa[a.s].a = a.e; nfa[a.s].b = s; return (Frag){ e, s }; }
static Frag plus(Frag a) { int s = etat(0); nfa[a.s].a = a.e; nfa[a.s].b = s; return (Frag){ a.e, s }; }
static Frag option(Frag a) { int e = etat(0); nfa[e].a = a.e; nfa[e].b = a.s; return (Frag){ e, a.s }; }

/* ---------- lecture des expressions ---------- */
typedef struct def { char *nom, *texte; struct def *s; } Def;
static Def *defs;
static const char *p;
static int profondeur;
static Frag expr(void);
static void met(Ensemble *e, int c) { e->bits[c >> 3] |= 1 << (c & 7); }
static int dans(const Ensemble *e, int c) { return e->bits[c >> 3] >> (c & 7) & 1; }
static int echappe(void)
{
    int c = (unsigned char)*p++;
    switch (c) {
    case 'n': return '\n'; case 't': return '\t'; case 'r': return '\r'; case 'f': return '\f'; case 'v': return '\v';
    case 'b': return '\b'; case 'a': return 7;
    case 'x': { int v = 0; while (isxdigit((unsigned char)*p)) v = v * 16 + (isdigit((unsigned char)*p) ? *p - '0' : (*p | 32) - 'a' + 10), p++; return v & 255; }
    case 0: p--; return '\\';
    }
    if (c >= '0' && c <= '7') { int v = c - '0'; for (int i = 0; i < 2 && *p >= '0' && *p <= '7'; i++) v = v * 8 + *p++ - '0'; return v & 255; }
    return c;
}
static void classe(Ensemble *e)
{
    static const struct { const char *n; int (*f)(int); } c[] = { { "alnum", isalnum }, { "alpha", isalpha }, { "blank", isblank }, { "cntrl", iscntrl },
        { "digit", isdigit }, { "graph", isgraph }, { "lower", islower }, { "print", isprint }, { "punct", ispunct }, { "space", isspace },
        { "upper", isupper }, { "xdigit", isxdigit } };
    int non = *p == '^';
    if (non) p++;
    for (int premier = 1; *p != ']' || premier; premier = 0) {
        if (!*p) meurs("%s", "« ] » manquant");
        if (p[0] == '[' && p[1] == ':') {
            const char *f = strstr(p + 2, ":]");
            unsigned i = 0;
            while (f && i < sizeof c / sizeof *c && !(strlen(c[i].n) == (size_t)(f - p - 2) && !strncmp(c[i].n, p + 2, f - p - 2))) i++;
            if (!f || i == sizeof c / sizeof *c) meurs("%s", "classe de caracteres inconnue");
            for (int k = 0; k < 256; k++) if (c[i].f(k)) met(e, k);
            p = f + 2;
            continue;
        }
        if (p[0] == '[' && (p[1] == '=' || p[1] == '.') && p[2] && p[3] == p[1] && p[4] == ']') { met(e, (unsigned char)p[2]); p += 5; continue; }
        int a = *p == '\\' ? (p++, echappe()) : (unsigned char)*p++, b = a;
        if (*p == '-' && p[1] && p[1] != ']') {
            p++;
            b = *p == '\\' ? (p++, echappe()) : (unsigned char)*p++;
            if (b < a) meurs("%s", "intervalle a l'envers");
        }
        for (int k = a; k <= b; k++) met(e, k);
    }
    p++;
    if (non) for (int i = 0; i < 32; i++) e->bits[i] = ~e->bits[i];
}
static int fin_expr(int c) { return !c || c == ' ' || c == '\t' || c == '\n'; }
static Frag atome(void)
{
    Ensemble e = { { 0 } };
    int c = (unsigned char)*p;
    if (c == '(') {
        p++; profondeur++;
        Frag f = expr();
        profondeur--;
        if (*p++ != ')') meurs("%s", "« ) » manquant");
        return f;
    }
    if (c == '"') {
        Frag f = vide();
        for (p++; *p != '"'; ) {
            if (!*p) meurs("%s", "guillemets non fermes");
            Ensemble x = { { 0 } };
            met(&x, *p == '\\' ? (p++, echappe()) : (unsigned char)*p++);
            f = suite(f, caracteres(&x));
        }
        p++;
        return f;
    }
    if (c == '{' && (isalpha((unsigned char)p[1]) || p[1] == '_')) {
        const char *f = strchr(p, '}');
        if (!f) meurs("%s", "« } » manquant");
        Def *d = defs;
        while (d && !(strlen(d->nom) == (size_t)(f - p - 1) && !strncmp(d->nom, p + 1, f - p - 1))) d = d->s;
        if (!d) meurs("definition inconnue : %s", copie(p, f - p + 1));
        const char *garde = f + 1;
        static int niveau;
        if (++niveau > 30) meurs("%s", "definition qui se contient");
        p = d->texte;
        profondeur++;
        Frag x = expr();
        profondeur--;
        if (*p) meurs("definition incorrecte : %s", d->texte);
        niveau--;
        p = garde;
        return x;
    }
    p++;
    if (c == '[') classe(&e);
    else if (c == '.') { for (int k = 0; k < 256; k++) if (k != '\n') met(&e, k); }
    else if (c == '\\') met(&e, echappe());
    else if (c == '*' || c == '+' || c == '?') meurs("%s", "repetition sans rien a repeter");
    else met(&e, c);
    return caracteres(&e);
}
static Frag repete(void)
{
    const char *debut = p;
    Frag f = atome();
    for (;;) {
        if (*p == '*') { p++; f = etoile(f); }
        else if (*p == '+') { p++; f = plus(f); }
        else if (*p == '?') { p++; f = option(f); }
        else if (*p == '{' && isdigit((unsigned char)p[1])) {
            const char *atome_fin = p;
            char *s;
            long m = strtol(p + 1, &s, 10), n = m;
            if (*s == ',') n = isdigit((unsigned char)s[1]) ? strtol(s + 1, &s, 10) : (s++, -1);
            if (*s != '}' || m > 255 || n > 255 || (n >= 0 && n < m)) meurs("%s", "repetition incorrecte");
            /* l'atome est relu pour chaque copie */
            Frag r = vide();
            long total = n < 0 ? m + 1 : n;
            for (long i = 0; i < total; i++) {
                p = debut;
                Frag x = atome();
                while (p < atome_fin) {
                    if (*p == '*') x = etoile(x); else if (*p == '+') x = plus(x); else if (*p == '?') x = option(x);
                    else meurs("%s", "repetitions enchainees non gerees");
                    p++;
                }
                if (i >= m) x = n < 0 ? etoile(x) : option(x);
                r = suite(r, x);
            }
            f = r;
            p = s + 1;
        } else return f;
    }
}
/* "$" n'est special qu'en fin de regle, "/" separe le contexte */
static int fin_suite(void)
{
    if (!profondeur) return fin_expr(*p) || *p == '|' || *p == '/' || (*p == '$' && fin_expr(p[1]));
    return !*p || *p == '|' || *p == ')';
}
static Frag terme(void)
{
    Frag f = vide();
    while (!fin_suite()) f = suite(f, repete());
    return f;
}
static Frag expr(void)
{
    Frag f = terme();
    while (*p == '|') { p++; f = ou_(f, terme()); }
    return f;
}

/* ---------- regles ---------- */
typedef struct {
    char *action;
    int bol;
    int total, gauche, droite;          /* entrees : tout le motif, r et s de "r/s" (-1 sinon) */
    unsigned long sc;                   /* conditions de depart, un bit par condition */
    int ligne;
} Regle;
static Regle regles[512];
static int nr;
static char *sc_nom[64];
static int sc_exclusive[64], nsc = 1;

/* ---------- construction deterministe ---------- */
typedef struct { int *noyau; int n; int *acc; int na; int *vers; } Det;
typedef struct { Det *d; int n, cap; } Dfa;
static int classes[256], nclasses;
static void fais_classes(void)
{
    nclasses = 1;
    memset(classes, 0, sizeof classes);
    for (int i = 0; i < nn; i++) {
        if (nfa[i].genre != 1) continue;
        int autre[512];
        memset(autre, -1, sizeof autre);
        int n = nclasses;
        for (int c = 0; c < 256; c++) {
            if (!dans(&nfa[i].e, c)) continue;
            int k = classes[c];
            if (autre[k] < 0) autre[k] = n++;
            classes[c] = autre[k];
        }
        /* renumerote sans trous */
        int num[512], m = 0;
        memset(num, -1, sizeof num);
        for (int c = 0; c < 256; c++) { if (num[classes[c]] < 0) num[classes[c]] = m++; classes[c] = num[classes[c]]; }
        nclasses = m;
    }
}
static void ferme(int s, char *vu, int *l, int *n)
{
    while (s >= 0 && !vu[s]) {
        vu[s] = 1;
        if (nfa[s].genre) { l[(*n)++] = s; return; }
        if (nfa[s].b >= 0) ferme(nfa[s].b, vu, l, n);
        s = nfa[s].a;
    }
}
static int cmp_int(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }
static int det(Dfa *d, int *l, int n)
{
    qsort(l, n, sizeof *l, cmp_int);
    for (int i = 0; i < d->n; i++) if (d->d[i].n == n && !memcmp(d->d[i].noyau, l, n * sizeof *l)) return i;
    if (d->n == d->cap) d->d = mem(d->d, (d->cap = d->cap * 2 + 64) * sizeof *d->d);
    if (d->n >= 30000) meurs("%s", "automate trop grand");
    Det *x = &d->d[d->n];
    x->n = n; x->noyau = mem(NULL, n * sizeof *l); memcpy(x->noyau, l, n * sizeof *l);
    x->acc = mem(NULL, n * sizeof *l); x->na = 0; x->vers = NULL;
    for (int i = 0; i < n; i++) if (nfa[l[i]].genre == 2) x->acc[x->na++] = nfa[l[i]].regle;
    qsort(x->acc, x->na, sizeof *x->acc, cmp_int);
    return d->n++;
}
/* les departs donnent les premiers etats ; l'etat 0 est l'impasse */
static void determinise(Dfa *d, int **departs, int *tailles, int nd, int *numeros)
{
    char *vu = mem(NULL, nn);
    int *l = mem(NULL, nn * sizeof *l), n = 0;
    det(d, l, 0);
    for (int k = 0; k < nd; k++) {
        memset(vu, 0, nn); n = 0;
        for (int i = 0; i < tailles[k]; i++) ferme(departs[k][i], vu, l, &n);
        numeros[k] = det(d, l, n);
    }
    for (int i = 0; i < d->n; i++) {
        int *vers = mem(NULL, nclasses * sizeof *vers);
        for (int c = 0; c < nclasses; c++) {
            int car = 0;
            while (car < 256 && classes[car] != c) car++;
            memset(vu, 0, nn); n = 0;
            for (int k = 0; k < d->d[i].n; k++) {
                Etat *e = &nfa[d->d[i].noyau[k]];
                if (e->genre == 1 && dans(&e->e, car)) ferme(e->a, vu, l, &n);
            }
            vers[c] = det(d, l, n);
        }
        d->d[i].vers = vers;
    }
    free(vu); free(l);
}

/* ---------- lecture de la description ---------- */
static char **lignes;
static int nl, il;
static int tableau_yytext;
static Texte en_tete, locales, fin_code;
static int cherche_sc(const char *n, size_t l)
{
    for (int i = 0; i < nsc; i++) if (strlen(sc_nom[i]) == l && !strncmp(sc_nom[i], n, l)) return i;
    return -1;
}
static void definitions(void)
{
    for (; il < nl; il++) {
        char *s = lignes[il];
        ligne = il + 1;
        if (!strcmp(s, "%%")) { il++; return; }
        if (!strcmp(s, "%{")) {
            for (il++; il < nl && strcmp(lignes[il], "%}"); il++) { chaine(&en_tete, lignes[il]); chaine(&en_tete, "\n"); }
            continue;
        }
        if (s[0] == '/' && s[1] == '*') {
            for (; il < nl; il++) { chaine(&en_tete, lignes[il]); chaine(&en_tete, "\n"); if (strstr(lignes[il], "*/")) break; }
            continue;
        }
        if (*s == ' ' || *s == '\t') { chaine(&en_tete, s); chaine(&en_tete, "\n"); continue; }
        if (!*s) continue;
        if (*s == '%') {
            if (!strncmp(s, "%array", 6)) tableau_yytext = 1;
            else if (!strncmp(s, "%pointer", 8)) tableau_yytext = 0;
            else if ((s[1] | 32) == 's' || (s[1] | 32) == 'x') {
                int x = (s[1] | 32) == 'x';
                char *q = s + strcspn(s, " \t");
                for (;;) {
                    q += strspn(q, " \t,");
                    size_t l = strcspn(q, " \t,");
                    if (!l) break;
                    if (nsc >= 64) meurs("%s", "trop de conditions de depart");
                    sc_nom[nsc] = copie(q, l); sc_exclusive[nsc++] = x;
                    q += l;
                }
            } else if (!strchr("penako", s[1])) meurs("directive inconnue : %s", s);
            continue;
        }
        size_t l = strcspn(s, " \t");
        char *t = s + l + strspn(s + l, " \t");
        size_t lt = strlen(t);
        while (lt && (t[lt - 1] == ' ' || t[lt - 1] == '\t')) lt--;
        Def *d = neuf(sizeof *d);
        d->nom = copie(s, l); d->texte = copie(t, lt); d->s = defs; defs = d;
    }
    meurs("%s", "« %% » manquant");
}
/* la fin d'une action en C : accolades equilibrees hors chaines et commentaires */
static int accolades(const char *s, int n, int *commentaire)
{
    for (; *s; s++) {
        if (*commentaire) { if (s[0] == '*' && s[1] == '/') { *commentaire = 0; s++; } continue; }
        if (s[0] == '/' && s[1] == '*') { *commentaire = 1; s++; }
        else if (s[0] == '/' && s[1] == '/') break;
        else if (*s == '"' || *s == '\'') { char g = *s; for (s++; *s && *s != g; s++) if (*s == '\\' && s[1]) s++; if (!*s) break; }
        else if (*s == '{') n++;
        else if (*s == '}') n--;
    }
    return n;
}
static void lit_regles(void)
{
    int bloc_sc = 0;
    unsigned long sc_bloc = 0;
    for (; il < nl; il++) {
        char *s = lignes[il];
        ligne = il + 1;
        if (!strcmp(s, "%%")) { il++; break; }
        if (!strcmp(s, "%{")) {
            for (il++; il < nl && strcmp(lignes[il], "%}"); il++) { chaine(&locales, lignes[il]); chaine(&locales, "\n"); }
            continue;
        }
        if (!*s) continue;
        if (*s == ' ' || *s == '\t') {
            if (!nr) { chaine(&locales, s); chaine(&locales, "\n"); }
            continue;
        }
        if (nr >= 512) meurs("%s", "trop de regles");
        Regle *r = &regles[nr];
        r->ligne = ligne;
        p = s;
        r->sc = 0;
        if (bloc_sc && *p == '}') { bloc_sc = 0; continue; }
        if (*p == '<' && strchr(p, '>')) {
            p++;
            if (*p == '*') { r->sc = ~0UL; p++; }
            else for (;;) {
                size_t l = strcspn(p, ",>");
                int k = cherche_sc(p, l);
                if (k < 0) meurs("condition de depart inconnue : %s", copie(p, l));
                r->sc |= 1UL << k;
                p += l;
                if (*p != ',') break;
                p++;
            }
            if (*p++ != '>') meurs("%s", "« > » manquant");
            if (*p == '{' && !p[1]) { bloc_sc = 1; sc_bloc = r->sc; continue; }
        } else if (bloc_sc) r->sc = sc_bloc;
        if (!r->sc) { r->sc = 1; for (int k = 1; k < nsc; k++) if (!sc_exclusive[k]) r->sc |= 1UL << k; }
        if (*p == '^') { r->bol = 1; p++; }
        Frag g = expr();
        r->gauche = r->droite = -1;
        int contexte = 0;
        Frag d = { 0, 0 };
        if (*p == '/') { p++; d = expr(); contexte = 1; }
        else if (*p == '$') {
            p++;
            Ensemble e = { { 0 } };
            met(&e, '\n');
            d = caracteres(&e); contexte = 1;
        }
        if (!fin_expr(*p)) meurs("expression incorrecte : %s", s);
        if (contexte) {
            /* r et s sont aussi garderes a part, pour retrouver la coupure */
            const char *apres = p;
            p = s; if (*p == '<') p = strchr(p, '>') + 1; if (*p == '^') p++;
            Frag g2 = expr();
            Frag d2;
            if (*p == '/') { p++; d2 = expr(); }
            else { Ensemble e = { { 0 } }; met(&e, '\n'); d2 = caracteres(&e); }
            int a1 = etat(2), a2 = etat(2);
            nfa[g2.s].a = a1; nfa[d2.s].a = a2;
            r->gauche = g2.e; r->droite = d2.e;
            p = apres;
            g = suite(g, d);
        }
        int acc = etat(2);
        nfa[acc].regle = nr;
        nfa[g.s].a = acc;
        r->total = g.e;
        /* l'action */
        p += strspn(p, " \t");
        Texte a = { 0 };
        ajoute(&a, "", 0);
        if (*p == '{') {
            int com = 0, n = accolades(p, 0, &com);
            chaine(&a, p);
            while (n > 0 && il + 1 < nl) { il++; chaine(&a, "\n"); chaine(&a, lignes[il]); n = accolades(lignes[il], n, &com); }
            if (n > 0) meurs("%s", "« } » manquant dans une action");
        } else chaine(&a, *p ? p : ";");
        r->action = a.p;
        nr++;
    }
    for (; il < nl; il++) { chaine(&fin_code, lignes[il]); chaine(&fin_code, "\n"); }
}

/* ---------- sortie ---------- */
static void table(FILE *o, const char *type, const char *nom, const int *v, int n)
{
    fprintf(o, "static const %s %s[%d] = {", type, nom, n ? n : 1);
    for (int i = 0; i < n; i++) fprintf(o, "%s%d,", i % 16 ? "" : "\n\t", v[i]);
    if (!n) fprintf(o, "0");
    fprintf(o, "\n};\n");
}
static void ecrit_automate(FILE *o, const char *nom, Dfa *d)
{
    int *t = mem(NULL, (size_t)d->n * nclasses * sizeof *t), *ou = mem(NULL, (d->n + 1) * sizeof *ou), *acc = NULL, na = 0;
    for (int i = 0; i < d->n; i++) {
        for (int c = 0; c < nclasses; c++) t[i * nclasses + c] = d->d[i].vers[c];
        ou[i] = na;
        for (int k = 0; k < d->d[i].na; k++) { acc = mem(acc, (na + 1) * sizeof *acc); acc[na++] = d->d[i].acc[k]; }
    }
    ou[d->n] = na;
    char n[64];
    snprintf(n, sizeof n, "yy%s_vers", nom); table(o, "short", n, t, d->n * nclasses);
    snprintf(n, sizeof n, "yy%s_ou", nom); table(o, "int", n, ou, d->n + 1);
    snprintf(n, sizeof n, "yy%s_acc", nom); table(o, "short", n, acc, na);
    free(t); free(ou); free(acc);
}
static const char *avant =
"#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n\n"
"FILE *yyin, *yyout;\nint yyleng;\nint yylex(void);\nint yywrap(void);\n"
"static int yy_sc, yy_bol = 1, yy_plus, yy_fini;\n"
"static char *yy_tampon;\nstatic size_t yy_cap, yy_fin, yy_pos;\n"
"#define BEGIN yy_sc =\n#define INITIAL 0\n#define YY_START yy_sc\n"
"#define ECHO ((void)fwrite(yytext, 1, yyleng, yyout))\n"
"static void yy_place(size_t n)\n{\n\tif (n <= yy_cap) return;\n\tyy_cap = n * 2 + 1024;\n\tyy_tampon = realloc(yy_tampon, yy_cap);\n"
"\tif (!yy_tampon) { fputs(\"lex : memoire insuffisante\\n\", stderr); exit(2); }\n}\n"
"/* assure que le caractere d'indice i est la ; 0 a la fin du texte */\n"
"static int yy_lit(size_t i)\n{\n\twhile (i >= yy_fin) {\n\t\tint c;\n\t\tif (yy_fini) return 0;\n\t\tc = getc(yyin);\n\t\tif (c == EOF) { yy_fini = 1; return 0; }\n"
"\t\tyy_place(yy_fin + 1);\n\t\tyy_tampon[yy_fin++] = c;\n\t}\n\treturn 1;\n}\n";
static const char *apres_texte =
"static void yy_compacte(void)\n{\n\tif (yy_pos < 4096) return;\n\tmemmove(yy_tampon, yy_tampon + yy_pos, yy_fin - yy_pos);\n\tyy_fin -= yy_pos;\n\tyy_pos = 0;\n}\n"
"static int input(void)\n{\n\tif (!yy_lit(yy_pos) && (yywrap() || (yy_fini = 0, !yy_lit(yy_pos)))) return 0;\n\tyy_bol = yy_tampon[yy_pos] == '\\n';\n\treturn (unsigned char)yy_tampon[yy_pos++];\n}\n"
"static void unput(int c)\n{\n\tif (!yy_pos) {\n\t\tyy_place(yy_fin + 64);\n\t\tmemmove(yy_tampon + 64, yy_tampon, yy_fin);\n\t\tyy_fin += 64;\n\t\tyy_pos = 64;\n\t}\n\tyy_tampon[--yy_pos] = c;\n}\n";
static void ecrit(FILE *o, Dfa *principal, int *departs, Dfa *contexte, int *cg, int *cd)
{
    fputs(avant, o);
    if (tableau_yytext) fputs("#ifndef YYLMAX\n#define YYLMAX 8192\n#endif\nchar yytext[YYLMAX];\n", o);
    else fputs("char *yytext;\nstatic size_t yy_tcap;\n", o);
    fputs("static void yy_texte(const char *s, size_t n)\n{\n\tsize_t d = yy_plus ? yyleng : 0;\n", o);
    if (tableau_yytext) fputs("\tif (d + n >= YYLMAX) { fputs(\"lex : motif trop long\\n\", stderr); exit(2); }\n", o);
    else fputs("\tif (d + n + 1 > yy_tcap) {\n\t\tyy_tcap = (d + n) * 2 + 256;\n\t\tyytext = realloc(yytext, yy_tcap);\n\t\tif (!yytext) exit(2);\n\t}\n", o);
    fputs("\tmemcpy(yytext + d, s, n);\n\tyyleng = d + n;\n\tyytext[yyleng] = 0;\n}\n", o);
    fputs(apres_texte, o);
    for (int k = 1; k < nsc; k++) fprintf(o, "#define %s %d\n", sc_nom[k], k);
    fputs("#define yymore() (yy_garde = 1)\n"
          "#define yyless(n) do { int yy_n = (n); yy_pos -= yyleng - yy_n; yyleng = yy_n; yytext[yyleng] = 0; } while (0)\n"
          "#define REJECT goto yy_rejette\n", o);
    fputs(en_tete.p ? en_tete.p : "", o);
    fputs("#ifndef YY_DECL\n#define YY_DECL int yylex(void)\n#endif\n", o);
    int c[256];
    for (int i = 0; i < 256; i++) c[i] = classes[i];
    table(o, "short", "yy_classe", c, 256);
    table(o, "short", "yy_depart", departs, 2 * nsc);
    ecrit_automate(o, "p", principal);
    fprintf(o, "#define YY_NC %d\n", nclasses);
    int contextes = 0;
    for (int i = 0; i < nr; i++) contextes |= regles[i].gauche >= 0;
    if (contextes) {
        ecrit_automate(o, "c", contexte);
        table(o, "short", "yy_gauche", cg, nr);
        table(o, "short", "yy_droite", cd, nr);
        /* r/s : la plus longue tete qui convient a r et dont le reste convient a s */
        fputs("static int yy_reconnait(int e, const char *s, int n)\n{\n\tint i;\n\tfor (i = 0; i < n && e; i++) e = yyc_vers[e * YY_NC + yy_classe[(unsigned char)s[i]]];\n\treturn yyc_ou[e + 1] > yyc_ou[e];\n}\n"
              "static int yy_coupe(int r, const char *s, int n)\n{\n\tint k;\n\tfor (k = n; k > 0; k--) if (yy_reconnait(yy_gauche[r], s, k) && yy_reconnait(yy_droite[r], s + k, n - k)) return k;\n\treturn 0;\n}\n", o);
    }
    fputs("static int *yy_chemin;\nstatic size_t yy_ccap;\nYY_DECL\n{\n\tint yy_garde;\n", o);
    fputs(locales.p ? locales.p : "", o);
    fputs("\tif (!yyin) yyin = stdin;\n\tif (!yyout) yyout = stdout;\n"
          "\tfor (;;) {\n\t\tint yy_e, yy_l, yy_k, yy_r;\n\t\tsize_t yy_n = 0, yy_debut;\n"
          "\t\tyy_compacte();\n"
          "\t\tif (!yy_lit(yy_pos)) {\n\t\t\tif (yywrap()) { yy_fini = 0; return 0; }\n\t\t\tyy_fini = 0;\n\t\t\tif (!yy_lit(yy_pos)) continue;\n\t\t}\n"
          "\t\tyy_debut = yy_pos;\n\t\tyy_e = yy_depart[2 * yy_sc + yy_bol];\n"
          "\t\twhile (yy_e) {\n\t\t\tif (yy_n + 2 > yy_ccap) {\n\t\t\t\tyy_ccap = yy_ccap * 2 + 256;\n\t\t\t\tyy_chemin = realloc(yy_chemin, yy_ccap * sizeof *yy_chemin);\n\t\t\t\tif (!yy_chemin) exit(2);\n\t\t\t}\n"
          "\t\t\tyy_chemin[yy_n] = yy_e;\n\t\t\tif (!yy_lit(yy_debut + yy_n)) { yy_n++; break; }\n"
          "\t\t\tyy_e = yyp_vers[yy_e * YY_NC + yy_classe[(unsigned char)yy_tampon[yy_debut + yy_n]]];\n\t\t\tyy_n++;\n\t\t}\n"
          "\t\t/* de la plus longue a la plus courte, puis dans l'ordre des regles */\n"
          "\t\tfor (yy_l = (int)yy_n - 1; yy_l > 0; yy_l--) {\n"
          "\t\t\tfor (yy_k = yyp_ou[yy_chemin[yy_l]]; yy_k < yyp_ou[yy_chemin[yy_l] + 1]; yy_k++) {\n"
          "\t\t\t\tint yy_longueur;\n\t\t\t\tyy_r = yyp_acc[yy_k];\n\t\t\t\tyy_longueur = yy_l;\n", o);
    if (contextes) fputs("\t\t\t\tif (yy_gauche[yy_r] && !(yy_longueur = yy_coupe(yy_r, yy_tampon + yy_debut, yy_l))) continue;\n", o);
    fputs("\t\t\t\tyy_texte(yy_tampon + yy_debut, yy_longueur);\n\t\t\t\tyy_pos = yy_debut + yy_longueur;\n"
          "\t\t\t\tif (yy_longueur) yy_bol = yy_tampon[yy_pos - 1] == '\\n';\n\t\t\t\tyy_garde = 0;\n\t\t\t\tyy_plus = 0;\n"
          "\t\t\t\tswitch (yy_r) {\n", o);
    for (int i = 0; i < nr; i++) {
        if (!strcmp(regles[i].action, "|")) { fprintf(o, "\t\t\t\tcase %d:\n", i); continue; }
        fprintf(o, "\t\t\t\tcase %d:\n\t\t\t\t{\n%s\n\t\t\t\t}\n\t\t\t\tgoto yy_suivant;\n", i, regles[i].action);
    }
    fputs("\t\t\t\t;\n\t\t\t\t}\n\t\t\t\tgoto yy_suivant;\n\t\tyy_rejette:\n\t\t\t\tyy_pos = yy_debut;\n\t\t\t\tif (yy_pos + yyleng > yy_fin) yyleng = yy_fin - yy_pos;\n\t\t\t}\n\t\t}\n"
          "\t\t/* rien ne convient : le caractere est recopie */\n"
          "\t\tyy_bol = yy_tampon[yy_debut] == '\\n';\n\t\tputc(yy_tampon[yy_debut], yyout);\n\t\tyy_pos = yy_debut + 1;\n\t\tyy_plus = 0;\n\t\tcontinue;\n"
          "\tyy_suivant:\n\t\tyy_plus = yy_garde;\n\t}\n}\n", o);
    fputs(fin_code.p ? fin_code.p : "", o);
}
int main(int ac, char **av)
{
    int c, sortie_std = 0, stats = 0, muet = 0;
    while ((c = getopt(ac, av, "tnv")) != -1) switch (c) {
        case 't': sortie_std = 1; break;
        case 'n': muet = 1; break;
        case 'v': stats = 1; break;
        default: fputs("usage: lex [-t] [-n|-v] [fichier ...]\n", stderr); return 2;
    }
    Texte tout = { 0 };
    ajoute(&tout, "", 0);
    for (int i = optind; i < ac || i == optind; i++) {
        FILE *f = i < ac && strcmp(av[i], "-") ? fopen(av[i], "r") : stdin;
        if (!f) meurs("impossible d'ouvrir %s", av[i]);
        int x;
        while ((x = getc(f)) != EOF) { char y = x; ajoute(&tout, &y, 1); }
        if (f != stdin) fclose(f);
    }
    for (char *s = tout.p; *s; ) {
        char *f = strchr(s, '\n');
        if (f) *f = 0;
        lignes = mem(lignes, (nl + 1) * sizeof *lignes);
        lignes[nl++] = s;
        if (!f) break;
        s = f + 1;
    }
    sc_nom[0] = "INITIAL";
    definitions();
    lit_regles();
    ligne = 0;
    fais_classes();
    /* un etat de depart par condition, au debut d'une ligne ou non */
    int **departs = mem(NULL, 2 * nsc * sizeof *departs), *tailles = mem(NULL, 2 * nsc * sizeof *tailles), *num = mem(NULL, 2 * nsc * sizeof *num);
    for (int k = 0; k < 2 * nsc; k++) {
        departs[k] = mem(NULL, (nr + 1) * sizeof **departs);
        tailles[k] = 0;
        for (int i = 0; i < nr; i++) if (regles[i].sc >> (k / 2) & 1 && (!regles[i].bol || (k & 1))) departs[k][tailles[k]++] = regles[i].total;
    }
    Dfa principal = { 0 }, contexte = { 0 };
    determinise(&principal, departs, tailles, 2 * nsc, num);
    int **cd_ = mem(NULL, (2 * nr + 1) * sizeof *cd_), *ct = mem(NULL, (2 * nr + 1) * sizeof *ct), *cn = mem(NULL, (2 * nr + 1) * sizeof *cn), nc = 0;
    int *cg = neuf((nr + 1) * sizeof *cg), *cd = neuf((nr + 1) * sizeof *cd);
    for (int i = 0; i < nr; i++) if (regles[i].gauche >= 0) {
        cd_[nc] = &regles[i].gauche; ct[nc++] = 1;
        cd_[nc] = &regles[i].droite; ct[nc++] = 1;
    }
    determinise(&contexte, cd_, ct, nc, cn);
    for (int i = 0, k = 0; i < nr; i++) if (regles[i].gauche >= 0) { cg[i] = cn[k++]; cd[i] = cn[k++]; }
    FILE *o = sortie_std ? stdout : fopen("lex.yy.c", "w");
    if (!o) meurs("%s", "impossible d'ecrire lex.yy.c");
    ecrit(o, &principal, num, &contexte, cg, cd);
    if (fflush(o) || (o != stdout && fclose(o))) meurs("%s", "erreur d'ecriture");
    if (stats && !muet) fprintf(sortie_std ? stderr : stdout, "%d regles, %d etats, %d classes de caracteres\n", nr, principal.n, nclasses);
    return 0;
}
