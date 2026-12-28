/* Le compilateur : un sous-ensemble de Fortran 77, traduit en assembleur x86_64.
   INTEGER et LOGICAL tiennent sur 64 bits ; REAL et DOUBLE PRECISION sont tous deux en double precision.
   Les variables sont statiques. Un sous-programme recoit dans rdi le tableau des adresses de ses arguments.
   Les blancs separent les mots (contrairement a la norme, ils comptent). */
#include "f77.h"
#include <stdarg.h>
#include <setjmp.h>

enum { T_INT, T_REEL, T_LOG, T_CAR };
enum { J_FIN, J_NOM, J_ENT, J_REEL, J_CHAINE, J_OP };
struct jeton { int g; char t[72]; };

struct noeud {
    int op, type, nb, lon;              /* lon : longueur d'un texte */
    struct noeud *a[20];
    struct sym *s;
    long ent;
    double reel;
    char nom[32], texte[72];
};
enum { N_ENT, N_REEL, N_LOG, N_TEXTE, N_VAR, N_ELEM, N_APPEL, N_BIN, N_NEG, N_NON, N_INTR };

struct sym {
    char nom[32];
    int type, lon, declare, ndim, arg, constante, common_;   /* arg : rang + 1 ; common_ : bloc + 1 */
    struct noeud *bas[3], *haut[3], *valeur;
    long deplacement;
    char *data;                         /* valeurs initiales, deja en assembleur */
    struct sym *suivant;
};
struct bloc { int genre; long l1, l2, l3; struct sym *var; char etiquette[8]; };
struct commun { char nom[32]; long taille, courant; };

static struct jeton j[400];
static int nj, pos, ligne_no, erreurs, unite, etiquettes, profondeur, nbloc, ncommun, genre_unite, temporaires;
static const char *fichier;
static struct sym *syms;
static struct bloc blocs[32];
static struct commun communs[32];
static struct sym *resultat;
static char nom_unite[32], *formats;
static size_t lformats;
static int implicite_aucun;
static jmp_buf reprise;

static void erreur(const char *f, ...)
{
    va_list a;
    va_start(a, f);
    dprintf(2, "%s:%d: ", fichier, ligne_no);
    vdprintf(2, f, a);
    dprintf(2, "\n");
    va_end(a);
    if (++erreurs > 20) exit(1);
    longjmp(reprise, 1);
}
static void e(const char *f, ...)
{
    va_list a;
    va_start(a, f);
    vfprintf(asmf, f, a);
    va_end(a);
    fputc('\n', asmf);
}

/* ---------- les mots d'une instruction ---------- */
static void ajoute(int g, const char *d, int n)
{
    if (nj >= 399) erreur("instruction trop longue");
    j[nj].g = g;
    if (n > 71) erreur("mot ou texte trop long");
    memcpy(j[nj].t, d, n);
    j[nj].t[n] = 0;
    if (g != J_CHAINE) for (char *p = j[nj].t; *p; p++) *p = tolower((unsigned char)*p);
    nj++;
}
static int point_mot(const char *s)         /* longueur d'un .xx. en s, ou 0 */
{
    static const char *const m[] = { ".lt.", ".le.", ".gt.", ".ge.", ".eq.", ".ne.", ".and.", ".or.", ".not.", ".true.", ".false.", ".eqv.", ".neqv.", NULL };
    for (int i = 0; m[i]; i++) if (!strncasecmp(s, m[i], strlen(m[i]))) return strlen(m[i]);
    return 0;
}
static void decoupe(const char *s)
{
    nj = pos = 0;
    while (*s) {
        unsigned char c = *s;
        int n;
        if (isspace(c)) { s++; continue; }
        if (c == '!' && s[1] != '=') break;
        const char *d = s;
        if (isalpha(c) || c == '_') {
            while (isalnum((unsigned char)*s) || *s == '_') s++;
            ajoute(J_NOM, d, s - d);
        } else if (isdigit(c) || (c == '.' && isdigit((unsigned char)s[1]))) {
            int reel = 0;
            while (isdigit((unsigned char)*s)) s++;
            if (*s == '.' && !point_mot(s)) { reel = 1; s++; while (isdigit((unsigned char)*s)) s++; }
            if ((tolower((unsigned char)*s) == 'e' || tolower((unsigned char)*s) == 'd') && (isdigit((unsigned char)s[1]) || ((s[1] == '+' || s[1] == '-') && isdigit((unsigned char)s[2])))) {
                reel = 1;
                s += 2;
                while (isdigit((unsigned char)*s)) s++;
            }
            ajoute(reel ? J_REEL : J_ENT, d, s - d);
        } else if (c == '\'' || c == '"') {
            char t[72];
            int k = 0;
            for (s++; ; s++) {
                if (!*s) erreur("texte non termine");
                if (*s == c) { if (s[1] != c) break; s++; }
                if (k >= 71) erreur("texte trop long");
                t[k++] = *s;
            }
            s++;
            ajoute(J_CHAINE, t, k);
        } else if (c == '.' && (n = point_mot(s))) { ajoute(J_OP, s, n); s += n; }
        else {
            n = (c == '*' && s[1] == '*') || ((c == '<' || c == '>' || c == '=' || c == '!') && s[1] == '=') ? 2 : 1;
            if (!strchr("+-*/=(),:<>!&|", c)) erreur("caractere inattendu : %c", c);
            ajoute(J_OP, s, n);
            s += n;
        }
    }
    j[nj].g = J_FIN; j[nj].t[0] = 0;
    j[nj + 1] = j[nj];
}
static int est(const char *t) { return (j[pos].g == J_OP || j[pos].g == J_NOM) && !strcmp(j[pos].t, t); }
static int prend(const char *t) { if (!est(t)) return 0; pos++; return 1; }
static void veut(const char *t) { if (!prend(t)) erreur("\"%s\" attendu avant \"%s\"", t, j[pos].t); }
static const char *veut_nom(void)
{
    if (j[pos].g != J_NOM) erreur("nom attendu avant \"%s\"", j[pos].t);
    if (strlen(j[pos].t) > 31) erreur("nom trop long");
    return j[pos++].t;
}

/* ---------- symboles et expressions ---------- */
static struct sym *trouve(const char *n)
{
    for (struct sym *s = syms; s; s = s->suivant) if (!strcmp(s->nom, n)) return s;
    return NULL;
}
static int type_implicite(const char *n) { return *n >= 'i' && *n <= 'n' ? T_INT : T_REEL; }
static struct sym *cree(const char *n)
{
    struct sym *s = trouve(n);
    if (s) return s;
    s = plus(NULL, sizeof *s);
    memset(s, 0, sizeof *s);
    snprintf(s->nom, sizeof s->nom, "%s", n);
    s->type = type_implicite(n);
    s->lon = 1;
    s->suivant = syms;
    syms = s;
    return s;
}
static struct sym *variable(const char *n)
{
    struct sym *s = trouve(n);
    if (s) return s;
    if (implicite_aucun) erreur("%s n'est pas declare", n);
    return cree(n);
}
static struct noeud *noeud(int op, int type)
{
    struct noeud *n = plus(NULL, sizeof *n);       /* jamais libere : un programme a la fois */
    memset(n, 0, sizeof *n);
    n->op = op; n->type = type;
    return n;
}
static struct noeud *expression(void);
static const struct { const char *nom, *fonction; int min, max, args, rend; } intr[] = {
    /* args : type attendu (-1 : selon les arguments) */
    { "sqrt", "sqrt", 1, 1, T_REEL, T_REEL }, { "dsqrt", "sqrt", 1, 1, T_REEL, T_REEL }, { "sin", "sin", 1, 1, T_REEL, T_REEL },
    { "cos", "cos", 1, 1, T_REEL, T_REEL }, { "tan", "tan", 1, 1, T_REEL, T_REEL }, { "atan", "atan", 1, 1, T_REEL, T_REEL },
    { "atan2", "atan2", 2, 2, T_REEL, T_REEL }, { "exp", "exp", 1, 1, T_REEL, T_REEL }, { "log", "log", 1, 1, T_REEL, T_REEL },
    { "alog", "log", 1, 1, T_REEL, T_REEL }, { "log10", "log10", 1, 1, T_REEL, T_REEL }, { "alog10", "log10", 1, 1, T_REEL, T_REEL },
    { "abs", "abs", 1, 1, -1, -1 }, { "iabs", "abs", 1, 1, T_INT, T_INT }, { "dabs", "abs", 1, 1, T_REEL, T_REEL },
    { "mod", "mod", 2, 2, -1, -1 }, { "amod", "mod", 2, 2, T_REEL, T_REEL }, { "sign", "sign", 2, 2, -1, -1 }, { "isign", "sign", 2, 2, T_INT, T_INT },
    { "max", "max", 2, 20, -1, -1 }, { "max0", "max", 2, 20, T_INT, T_INT }, { "amax1", "max", 2, 20, T_REEL, T_REEL },
    { "min", "min", 2, 20, -1, -1 }, { "min0", "min", 2, 20, T_INT, T_INT }, { "amin1", "min", 2, 20, T_REEL, T_REEL },
    { "int", "int", 1, 1, -1, T_INT }, { "ifix", "int", 1, 1, T_REEL, T_INT }, { "nint", "nint", 1, 1, T_REEL, T_INT },
    { "float", "reel", 1, 1, -1, T_REEL }, { "real", "reel", 1, 1, -1, T_REEL }, { "dble", "reel", 1, 1, -1, T_REEL },
    { "len", "len", 1, 1, T_CAR, T_INT }, { "ichar", "ichar", 1, 1, T_CAR, T_INT }, { "index", "index", 2, 2, T_CAR, T_INT } };

static int arguments(struct noeud **a, int max)
{
    int n = 0;
    veut("(");
    if (!prend(")")) {
        do {
            if (n >= max) erreur("trop d'arguments");
            a[n++] = expression();
        } while (prend(","));
        veut(")");
    }
    return n;
}
static struct noeud *designe(const char *nom)
{
    struct sym *s = trouve(nom);
    if (s && s->constante) return s->valeur;
    if (est("(") && !(s && s->ndim)) {                       /* un appel de fonction */
        if (!s || !s->declare) for (size_t i = 0; i < sizeof intr / sizeof *intr; i++) if (!strcmp(nom, intr[i].nom)) {
            struct noeud *n = noeud(N_INTR, 0);
            n->nb = arguments(n->a, 20);
            if (n->nb < intr[i].min || n->nb > intr[i].max) erreur("%s : mauvais nombre d'arguments", nom);
            int t = intr[i].args;
            if (t < 0) { t = T_INT; for (int k = 0; k < n->nb; k++) if (n->a[k]->type == T_REEL) t = T_REEL; }
            for (int k = 0; k < n->nb; k++) if ((t == T_CAR) != (n->a[k]->type == T_CAR)) erreur("%s : type d'argument", nom);
            n->type = intr[i].rend < 0 ? t : intr[i].rend;
            n->ent = t;
            snprintf(n->nom, sizeof n->nom, "%s", intr[i].fonction);
            return n;
        }
        struct noeud *n = noeud(N_APPEL, s ? s->type : type_implicite(nom));
        snprintf(n->nom, sizeof n->nom, "%s", nom);
        n->nb = arguments(n->a, 20);
        if (n->type == T_CAR) erreur("fonction de type CHARACTER non traitee");
        return n;
    }
    s = variable(nom);
    struct noeud *n = noeud(N_VAR, s->type);
    n->s = s;
    n->lon = s->lon;
    if (prend("(")) {
        if (!s->ndim) erreur("%s n'est pas un tableau", nom);
        n->op = N_ELEM;
        do {
            if (n->nb >= s->ndim) erreur("%s : trop d'indices", nom);
            struct noeud *i = expression();
            if (i->type != T_INT) erreur("indice non entier");
            n->a[n->nb++] = i;
        } while (prend(","));
        veut(")");
        if (n->nb != s->ndim) erreur("%s : indices manquants", nom);
    }
    return n;
}
static struct noeud *primaire(void)
{
    struct noeud *n;
    if (j[pos].g == J_ENT) { n = noeud(N_ENT, T_INT); n->ent = strtol(j[pos++].t, NULL, 10); return n; }
    if (j[pos].g == J_REEL) {
        char t[72];
        snprintf(t, sizeof t, "%s", j[pos++].t);
        for (char *p = t; *p; p++) if (*p == 'd') *p = 'e';
        n = noeud(N_REEL, T_REEL); n->reel = strtod(t, NULL); return n;
    }
    if (j[pos].g == J_CHAINE) {
        n = noeud(N_TEXTE, T_CAR);
        snprintf(n->texte, sizeof n->texte, "%s", j[pos++].t);
        n->lon = strlen(n->texte);
        return n;
    }
    if (prend(".true.")) { n = noeud(N_LOG, T_LOG); n->ent = 1; return n; }
    if (prend(".false.")) return noeud(N_LOG, T_LOG);
    if (prend("(")) { n = expression(); veut(")"); return n; }
    return designe(veut_nom());
}
static struct noeud *binaire(int op, struct noeud *a, struct noeud *b)
{
    int t;
    if (op == '&' || op == '|' || op == 'E' || op == 'N') {
        if (a->type != T_LOG || b->type != T_LOG) erreur("operateur logique sur autre chose qu'un LOGICAL");
        t = T_LOG;
    } else if (strchr("<>lg=#", op)) {
        if ((a->type == T_CAR) != (b->type == T_CAR)) erreur("comparaison de types differents");
        t = T_LOG;
    } else {
        if (a->type >= T_LOG || b->type >= T_LOG) erreur("calcul sur autre chose qu'un nombre");
        t = a->type == T_REEL || b->type == T_REEL ? T_REEL : T_INT;
    }
    struct noeud *n = noeud(N_BIN, t);
    n->ent = op; n->a[0] = a; n->a[1] = b;
    return n;
}
static struct noeud *puissance(void)
{
    struct noeud *a = primaire();
    if (!prend("**")) return a;
    int moins = prend("-");
    struct noeud *b = puissance();
    if (moins) { struct noeud *m = noeud(N_NEG, b->type); m->a[0] = b; b = m; }
    return binaire('^', a, b);
}
static struct noeud *terme(void)
{
    struct noeud *a = puissance();
    for (;;) {
        if (prend("*")) a = binaire('*', a, puissance());
        else if (prend("/")) a = binaire('/', a, puissance());
        else return a;
    }
}
static struct noeud *somme(void)
{
    struct noeud *a;
    if (prend("-")) { struct noeud *x = terme(); if (x->type >= T_LOG) erreur("signe - mal place"); a = noeud(N_NEG, x->type); a->a[0] = x; }
    else { prend("+"); a = terme(); }
    for (;;) {
        if (prend("+")) a = binaire('+', a, terme());
        else if (prend("-")) a = binaire('-', a, terme());
        else return a;
    }
}
static struct noeud *relation(void)
{
    static const struct { const char *a, *b; int op; } r[] = { { ".lt.", "<", '<' }, { ".gt.", ">", '>' }, { ".le.", "<=", 'l' },
        { ".ge.", ">=", 'g' }, { ".eq.", "==", '=' }, { ".ne.", "!=", '#' } };
    struct noeud *a = somme();
    for (int i = 0; i < 6; i++) if (prend(r[i].a) || prend(r[i].b)) return binaire(r[i].op, a, somme());
    return a;
}
static struct noeud *negation(void)
{
    if (prend(".not.") || prend("!")) {
        struct noeud *n = noeud(N_NON, T_LOG);
        n->a[0] = negation();
        if (n->a[0]->type != T_LOG) erreur(".not. sur autre chose qu'un LOGICAL");
        return n;
    }
    return relation();
}
static struct noeud *conjonction(void)
{
    struct noeud *a = negation();
    while (prend(".and.") || prend("&")) a = binaire('&', a, negation());
    return a;
}
static struct noeud *disjonction(void)
{
    struct noeud *a = conjonction();
    while (prend(".or.") || prend("|")) a = binaire('|', a, conjonction());
    return a;
}
static struct noeud *expression(void)
{
    struct noeud *a = disjonction();
    for (;;) {
        if (prend(".eqv.")) a = binaire('E', a, disjonction());
        else if (prend(".neqv.")) a = binaire('N', a, disjonction());
        else return a;
    }
}
/* la valeur d'une expression constante entiere (dimensions, PARAMETER) */
static int constante(const struct noeud *n, long *v)
{
    long a, b;
    if (n->op == N_ENT) { *v = n->ent; return 1; }
    if (n->op == N_NEG && constante(n->a[0], &a)) { *v = -a; return 1; }
    if (n->op != N_BIN || n->type != T_INT || !constante(n->a[0], &a) || !constante(n->a[1], &b)) return 0;
    if (n->ent == '+') *v = a + b; else if (n->ent == '-') *v = a - b; else if (n->ent == '*') *v = a * b;
    else if (n->ent == '/' && b) *v = a / b; else return 0;
    return 1;
}

/* ---------- le code ---------- */
static void pousse(int type)
{
    if (type == T_REEL) { e("\tsubq $8, %%rsp"); e("\tmovsd %%xmm0, (%%rsp)"); }
    else e("\tpushq %%rax");
    profondeur++;
}
static void depile(const char *registre) { e("\tpopq %s", registre); profondeur--; }
/* rsp doit etre multiple de 16 a l'appel d'une fonction C */
static void appelle(const char *f)
{
    if (profondeur & 1) e("\tsubq $8, %%rsp");
    e("\tcall %s", f);
    if (profondeur & 1) e("\taddq $8, %%rsp");
}
static void convertit(int de, int vers)
{
    if (de == vers) return;
    if (de == T_INT && vers == T_REEL) e("\tcvtsi2sdq %%rax, %%xmm0");
    else if (de == T_REEL && vers == T_INT) e("\tcvttsd2si %%xmm0, %%rax");
    else erreur("types incompatibles");
}
static void texte_dans_data(const char *etiquette, const char *t)
{
    FILE *m = tmpfile();
    if (!m) erreur("fichier temporaire impossible");
    fprintf(m, "%s:\n\t.byte ", etiquette);
    for (const char *p = t; *p; p++) fprintf(m, "%d,", (unsigned char)*p);
    fprintf(m, "0\n");
    long n = ftell(m);
    rewind(m);
    formats = plus(formats, lformats + n + 1);
    lformats += fread(formats + lformats, 1, n, m);
    fclose(m);
}
static void code(struct noeud *n);
static void adresse(struct noeud *n);
static void valeur(struct noeud *n, int type) { code(n); convertit(n->type, type); }
/* l'adresse d'un element, dans rax */
static void adresse(struct noeud *n)
{
    struct sym *s = n->s;
    if (n->op == N_ELEM) {
        e("\tmovq $0, %%rax");
        pousse(T_INT);
        for (int d = s->ndim - 1; d >= 0; d--) {
            if (d < s->ndim - 1) {                        /* total *= etendue de la dimension d */
                valeur(s->haut[d], T_INT);
                pousse(T_INT);
                valeur(s->bas[d], T_INT);
                depile("%rdx");
                e("\tsubq %%rax, %%rdx");
                e("\taddq $1, %%rdx");
                depile("%rax");
                e("\timulq %%rdx, %%rax");
                pousse(T_INT);
            }
            valeur(n->a[d], T_INT);
            pousse(T_INT);
            valeur(s->bas[d], T_INT);
            depile("%rdx");
            e("\tsubq %%rax, %%rdx");
            depile("%rax");
            e("\taddq %%rdx, %%rax");
            pousse(T_INT);
        }
        depile("%rax");
        e("\timulq $%d, %%rax", s->type == T_CAR ? s->lon : 8);
        pousse(T_INT);
    }
    if (s->arg) e("\tmovq V%d_%s(%%rip), %%rax", unite, s->nom);
    else if (s->common_) e("\tleaq C_%s+%ld(%%rip), %%rax", communs[s->common_ - 1].nom, s->deplacement);
    else e("\tleaq V%d_%s(%%rip), %%rax", unite, s->nom);
    if (n->op == N_ELEM) { depile("%rdx"); e("\taddq %%rdx, %%rax"); }
}
static void charge(int type)                              /* (%rax) -> la valeur */
{
    if (type == T_REEL) e("\tmovsd (%%rax), %%xmm0");
    else if (type != T_CAR) e("\tmovq (%%rax), %%rax");
}
/* appel d'un sous-programme : les adresses des arguments dans un tableau sur la pile */
static void sous_programme(const char *nom, struct noeud **a, int nb)
{
    int place = nb + ((nb + profondeur) & 1);
    if (place) e("\tsubq $%d, %%rsp", 8 * place);
    profondeur += place;
    for (int i = 0; i < nb; i++) {
        struct noeud *x = a[i];
        if (x->op == N_VAR || x->op == N_ELEM) adresse(x);
        else if (x->op == N_TEXTE) code(x);
        else {
            int t = ++temporaires;
            code(x);
            if (x->type == T_REEL) e("\tmovsd %%xmm0, T%d(%%rip)", t);
            else e("\tmovq %%rax, T%d(%%rip)", t);
            e("\tleaq T%d(%%rip), %%rax", t);
        }
        e("\tmovq %%rax, %d(%%rsp)", 8 * i);
    }
    e("\tmovq %%rsp, %%rdi");
    struct sym *s = trouve(nom);
    if (s && s->arg) erreur("sous-programme passe en argument : non traite");
    char f[40];
    snprintf(f, sizeof f, "%s_", nom);
    appelle(f);
    if (place) e("\taddq $%d, %%rsp", 8 * place);
    profondeur -= place;
}
static void intrinseque(struct noeud *n)
{
    int t = n->ent;
    const char *f = n->nom;
    if (t == T_CAR) {
        if (!strcmp(f, "len")) e("\tmovq $%d, %%rax", n->a[0]->lon);
        else if (!strcmp(f, "ichar")) { code(n->a[0]); e("\tmovzbq (%%rax), %%rax"); }
        else {
            code(n->a[0]); pousse(T_INT);
            code(n->a[1]); e("\tmovq %%rax, %%rdx"); depile("%rdi");
            e("\tmovq $%d, %%rsi", n->a[0]->lon);
            e("\tmovq $%d, %%rcx", n->a[1]->lon);
            appelle("f77_indice");
        }
        return;
    }
    if (!strcmp(f, "int")) { valeur(n->a[0], n->a[0]->type); convertit(n->a[0]->type, T_INT); return; }
    if (!strcmp(f, "reel")) { valeur(n->a[0], n->a[0]->type); convertit(n->a[0]->type, T_REEL); return; }
    if (!strcmp(f, "nint")) { valeur(n->a[0], T_REEL); appelle("f77_nint"); return; }
    valeur(n->a[0], t);
    for (int i = 1; i < (n->nb > 1 ? n->nb : 1); i++) {
        pousse(t);
        valeur(n->a[i], t);
        if (t == T_REEL) { e("\tmovsd %%xmm0, %%xmm1"); e("\tmovsd (%%rsp), %%xmm0"); e("\taddq $8, %%rsp"); profondeur--; }
        else { e("\tmovq %%rax, %%rsi"); depile("%rdi"); }
        char g[32];
        snprintf(g, sizeof g, "f77_%c%s", t == T_INT ? 'i' : 'd', f);
        appelle(strcmp(f, "atan2") ? g : "atan2");
    }
    if (n->nb == 1) {
        if (t == T_INT) e("\tmovq %%rax, %%rdi");
        appelle(strcmp(f, "abs") ? f : t == T_INT ? "f77_iabs" : "fabs");
    }
}
static void code(struct noeud *n)
{
    switch (n->op) {
    case N_ENT: case N_LOG: e("\tmovabsq $%ld, %%rax", n->ent); return;
    case N_REEL: { unsigned long b; memcpy(&b, &n->reel, 8); e("\tmovabsq $%ld, %%rax", (long)b); e("\tmovq %%rax, %%xmm0"); return; }
    case N_TEXTE: {
        char l[24];
        snprintf(l, sizeof l, "K%d", ++etiquettes);
        texte_dans_data(l, n->texte);
        e("\tleaq %s(%%rip), %%rax", l);
        return;
    }
    case N_VAR: case N_ELEM:
        if (n->s->ndim && n->op == N_VAR) erreur("%s : indices manquants", n->s->nom);
        adresse(n); charge(n->type); return;
    case N_APPEL: sous_programme(n->nom, n->a, n->nb); return;
    case N_INTR: intrinseque(n); return;
    case N_NON: code(n->a[0]); e("\txorq $1, %%rax"); return;
    case N_NEG:
        code(n->a[0]);
        if (n->type == T_INT) e("\tnegq %%rax");
        else { e("\tmovq %%xmm0, %%rax"); e("\tmovabsq $%ld, %%rdx", (long)(1UL << 63)); e("\txorq %%rdx, %%rax"); e("\tmovq %%rax, %%xmm0"); }
        return;
    }
    struct noeud *a = n->a[0], *b = n->a[1];
    int op = n->ent, t = a->type == T_REEL || b->type == T_REEL ? T_REEL : a->type;
    if (t == T_CAR) {
        code(a); pousse(T_INT);
        code(b); e("\tmovq %%rax, %%rdx"); depile("%rdi");
        e("\tmovq $%d, %%rsi", a->lon);
        e("\tmovq $%d, %%rcx", b->lon);
        appelle("f77_compare");
        e("\tcmpq $0, %%rax");
        e("\tset%s %%al", op == '<' ? "l" : op == '>' ? "g" : op == 'l' ? "le" : op == 'g' ? "ge" : op == '=' ? "e" : "ne");
        e("\tmovzbq %%al, %%rax");
        return;
    }
    if (op == '^' && t == T_REEL && b->type == T_INT) {   /* puissance entiere d'un reel */
        valeur(a, T_REEL); pousse(T_REEL);
        code(b); e("\tmovq %%rax, %%rdi");
        e("\tmovsd (%%rsp), %%xmm0"); e("\taddq $8, %%rsp"); profondeur--;
        appelle("f77_dpuissance");
        return;
    }
    valeur(a, t); pousse(t);
    valeur(b, t);
    if (t == T_REEL) {
        e("\tmovsd %%xmm0, %%xmm1"); e("\tmovsd (%%rsp), %%xmm0"); e("\taddq $8, %%rsp"); profondeur--;
        if (op == '+') e("\taddsd %%xmm1, %%xmm0");
        else if (op == '-') e("\tsubsd %%xmm1, %%xmm0");
        else if (op == '*') e("\tmulsd %%xmm1, %%xmm0");
        else if (op == '/') e("\tdivsd %%xmm1, %%xmm0");
        else if (op == '^') appelle("pow");
        else {
            e("\tucomisd %%xmm1, %%xmm0");
            e("\tset%s %%al", op == '<' ? "b" : op == '>' ? "a" : op == 'l' ? "be" : op == 'g' ? "ae" : op == '=' ? "e" : "ne");
            e("\tmovzbq %%al, %%rax");
        }
        return;
    }
    e("\tmovq %%rax, %%rcx");
    depile("%rax");
    if (op == '+') e("\taddq %%rcx, %%rax");
    else if (op == '-') e("\tsubq %%rcx, %%rax");
    else if (op == '*') e("\timulq %%rcx, %%rax");
    else if (op == '/') { e("\tmovq %%rax, %%rdi"); e("\tmovq %%rcx, %%rsi"); appelle("f77_idiv"); }
    else if (op == '^') { e("\tmovq %%rax, %%rdi"); e("\tmovq %%rcx, %%rsi"); appelle("f77_ipuissance"); }
    else if (op == '&') e("\tandq %%rcx, %%rax");
    else if (op == '|') e("\torq %%rcx, %%rax");
    else if (op == 'N') e("\txorq %%rcx, %%rax");
    else if (op == 'E') { e("\txorq %%rcx, %%rax"); e("\txorq $1, %%rax"); }
    else {
        e("\tcmpq %%rcx, %%rax");
        e("\tset%s %%al", op == '<' ? "l" : op == '>' ? "g" : op == 'l' ? "le" : op == 'g' ? "ge" : op == '=' ? "e" : "ne");
        e("\tmovzbq %%al, %%rax");
    }
}
/* range la valeur de x dans la variable designee par v */
static void affecte(struct noeud *v, struct noeud *x)
{
    if (v->op != N_VAR && v->op != N_ELEM) erreur("on ne peut pas affecter cela");
    if (v->s->ndim && v->op == N_VAR) erreur("%s : indices manquants", v->s->nom);
    if (v->type == T_CAR) {
        if (x->type != T_CAR) erreur("un texte est attendu");
        code(x); pousse(T_INT);
        adresse(v); e("\tmovq %%rax, %%rdi"); depile("%rdx");
        e("\tmovq $%d, %%rsi", v->lon);
        e("\tmovq $%d, %%rcx", x->lon);
        appelle("f77_copie");
        return;
    }
    valeur(x, v->type);
    pousse(v->type);
    adresse(v);
    depile("%rdx");
    e("\tmovq %%rdx, (%%rax)");
}

/* ---------- declarations ---------- */
static void dimensions(struct sym *s)
{
    if (s->ndim) erreur("%s deja dimensionne", s->nom);
    do {
        if (s->ndim >= 3) erreur("trois dimensions au plus");
        struct noeud *a = expression(), *b = NULL;
        if (prend(":")) b = expression();
        struct noeud *un = noeud(N_ENT, T_INT);
        un->ent = 1;
        s->bas[s->ndim] = b ? a : un;
        s->haut[s->ndim] = b ? b : a;
        s->ndim++;
    } while (prend(","));
    veut(")");
}
static long elements(const struct sym *s)
{
    long n = 1, a, b;
    for (int d = 0; d < s->ndim; d++) {
        if (!constante(s->bas[d], &a) || !constante(s->haut[d], &b) || b < a || b - a >= 1000000) erreur("%s : dimension constante attendue", s->nom);
        n *= b - a + 1;
        if (n > 1000000) erreur("%s : tableau trop grand", s->nom);
    }
    return n;
}
static void declare(int type, int lon)
{
    do {
        struct sym *s = cree(veut_nom());
        s->type = type; s->declare = 1; s->lon = lon;
        if (prend("(")) dimensions(s);
        if (prend("*")) {
            if (type != T_CAR || j[pos].g != J_ENT) erreur("longueur mal placee");
            s->lon = atoi(j[pos++].t);
        }
        if (s->lon < 1 || s->lon > 4096) erreur("longueur de CHARACTER");
    } while (prend(","));
}
static void bloc_common(void)
{
    do {
        const char *nom = "blanc";
        if (prend("/")) { if (!est("/")) nom = veut_nom(); veut("/"); }
        int c = 0;
        while (c < ncommun && strcmp(communs[c].nom, nom)) c++;
        if (c == ncommun) {
            if (ncommun >= 32) erreur("trop de blocs common");
            snprintf(communs[c].nom, sizeof communs[c].nom, "%s", nom);
            communs[c].taille = 0;
            ncommun++;
        }
        do {
            struct sym *s = variable(veut_nom());
            if (prend("(")) dimensions(s);
            if (s->arg || s->common_) erreur("%s ne peut pas etre dans common", s->nom);
            s->common_ = c + 1;
            s->deplacement = communs[c].courant;
            long t = elements(s) * (s->type == T_CAR ? s->lon : 8);
            communs[c].courant += (t + 7) & ~7L;
            if (communs[c].courant > communs[c].taille) communs[c].taille = communs[c].courant;
            prend(",");
        } while (j[pos].g == J_NOM);
    } while (est("/"));
}
/* data a, b / 1, 2 /, t / 10*0 / */
static void donnees(void)
{
    do {
        struct sym *s[32];
        int ns = 0;
        do {
            if (ns >= 32) erreur("trop de noms dans DATA");
            s[ns] = variable(veut_nom());
            if (s[ns]->arg || s[ns]->common_ || est("(")) erreur("DATA : variables locales entieres seulement");
            ns++;
        } while (prend(","));
        veut("/");
        int v = 0;
        long reste = 0, fois = 0;
        struct noeud *x = NULL;
        FILE *m = NULL;
        for (;;) {
            if (!fois) {
                if (x && !prend(",")) break;
                long r = 1;
                if (j[pos].g == J_ENT && !strcmp(j[pos + 1].t, "*")) r = atol(j[pos].t), pos += 2;
                int moins = prend("-");
                x = primaire();
                if (moins) { if (x->op == N_ENT) x->ent = -x->ent; else if (x->op == N_REEL) x->reel = -x->reel; else erreur("DATA : constante attendue"); }
                if (x->op > N_TEXTE) erreur("DATA : constante attendue");
                fois = r;
                if (fois < 1) erreur("DATA : repetition");
            }
            if (!reste) {
                if (v >= ns) erreur("DATA : trop de valeurs");
                reste = elements(s[v]);
                m = tmpfile();
                if (!m) erreur("fichier temporaire impossible");
            }
            struct sym *c = s[v];
            if ((c->type == T_CAR) != (x->type == T_CAR)) erreur("DATA : type de %s", c->nom);
            if (c->type == T_CAR) {
                fprintf(m, "\t.byte ");
                for (int i = 0; i < c->lon; i++) fprintf(m, "%d%s", i < x->lon ? (unsigned char)x->texte[i] : ' ', i < c->lon - 1 ? "," : "\n");
            } else {
                unsigned long bits;
                if (c->type == T_REEL) { double d = x->type == T_REEL ? x->reel : (double)x->ent; memcpy(&bits, &d, 8); }
                else bits = x->type == T_REEL ? (long)x->reel : x->ent;
                fprintf(m, "\t.quad %ld\n", (long)bits);
            }
            fois--;
            if (!--reste) {
                long n = ftell(m);
                rewind(m);
                c->data = plus(NULL, n + 1);
                c->data[fread(c->data, 1, n, m)] = 0;
                fclose(m);
                v++;
                if (v == ns && !fois) break;
            }
        }
        if (v != ns || fois) erreur("DATA : nombre de valeurs");
        veut("/");
    } while (prend(","));
}

/* ---------- entrees et sorties ---------- */
static void liste_es(int ecrire)
{
    if (j[pos].g == J_FIN) return;
    do {
        struct noeud *x = expression();
        if (!ecrire && x->op != N_VAR && x->op != N_ELEM) erreur("READ : une variable est attendue");
        long n = 1;
        int tableau = x->op == N_VAR && x->s->ndim;
        if (tableau) n = elements(x->s);
        for (long k = 0; k < n; k++) {
            struct noeud *y = x;
            if (tableau) {                         /* le tableau entier, dans l'ordre des colonnes */
                adresse(x);
                e("\tleaq %ld(%%rax), %%rax", k * (x->type == T_CAR ? x->lon : 8));
                if (ecrire) charge(x->type);
            } else if (ecrire) code(y);
            else adresse(y);
            if (ecrire) {
                if (x->type == T_REEL) appelle("f77_ecrit_d");
                else {
                    e("\tmovq %%rax, %%rdi");
                    if (x->type == T_CAR) e("\tmovq $%d, %%rsi", x->lon);
                    appelle(x->type == T_CAR ? "f77_ecrit_c" : x->type == T_LOG ? "f77_ecrit_l" : "f77_ecrit_i");
                }
            } else {
                e("\tmovq %%rax, %%rdi");
                if (x->type == T_CAR) e("\tmovq $%d, %%rsi", x->lon);
                appelle(x->type == T_CAR ? "f77_lit_c" : x->type == T_REEL ? "f77_lit_d" : x->type == T_LOG ? "f77_lit_l" : "f77_lit_i");
            }
        }
    } while (prend(","));
}
/* le format : *, une etiquette ou un texte ; rdi = adresse du texte ou 0 */
static void format(void)
{
    if (prend("*")) e("\tmovq $0, %%rdi");
    else if (j[pos].g == J_ENT) e("\tleaq F%d_%s(%%rip), %%rdi", unite, j[pos++].t);
    else if (j[pos].g == J_CHAINE) { code(primaire()); e("\tmovq %%rax, %%rdi"); }
    else erreur("format attendu : *, etiquette ou texte");
}
static void ecriture(int print)
{
    if (print) {
        format();
        appelle("f77_debut");
        if (!prend(",") && j[pos].g != J_FIN) erreur("\",\" attendu");
    } else {
        veut("(");
        if (!prend("*")) { if (j[pos].g != J_ENT || strcmp(j[pos].t, "6")) erreur("WRITE : unite * ou 6 seulement"); pos++; }
        veut(",");
        format();
        veut(")");
        appelle("f77_debut");
    }
    liste_es(1);
    appelle("f77_fin");
}
static void lecture(void)
{
    if (prend("*")) { if (j[pos].g != J_FIN) veut(","); }
    else {
        veut("(");
        if (!prend("*")) { if (j[pos].g != J_ENT || strcmp(j[pos].t, "5")) erreur("READ : unite * ou 5 seulement"); pos++; }
        veut(",");
        veut("*");
        veut(")");
    }
    appelle("f77_debut_lecture");
    liste_es(0);
}

/* ---------- unites et instructions ---------- */
static void saut(const char *cond, const char *etiquette) { e("\t%s U%d_%s", cond, unite, etiquette); }
static const char *veut_etiquette(void)
{
    if (j[pos].g != J_ENT) erreur("etiquette attendue");
    return j[pos++].t;
}
static void ouvre(const char *nom, int genre)          /* genre 0 : programme, 1 : subroutine, 2 : function */
{
    unite++;
    genre_unite = genre;
    syms = NULL; resultat = NULL; implicite_aucun = 0; profondeur = 0;
    snprintf(nom_unite, sizeof nom_unite, "%s", nom);
    for (int c = 0; c < ncommun; c++) communs[c].courant = 0;
    e("\t.text");
    if (!genre) {
        e("\t.globl main");
        e("main:");
    } else {
        e("\t.globl %s_", nom);
        e("%s_:", nom);
    }
    e("\tpushq %%rbp");
    e("\tmovq %%rsp, %%rbp");
    if (!genre) appelle("f77_commence");
}
static void parametres(void)
{
    int rang = 0;
    if (!prend("(")) return;
    if (prend(")")) return;
    do {
        struct sym *s = cree(veut_nom());
        s->arg = ++rang;
        e("\tmovq %d(%%rdi), %%rax", 8 * (rang - 1));
        e("\tmovq %%rax, V%d_%s(%%rip)", unite, s->nom);
    } while (prend(","));
    veut(")");
}
static void retour(void)
{
    if (genre_unite == 2) {
        if (resultat->type == T_REEL) e("\tmovsd V%d_%s(%%rip), %%xmm0", unite, resultat->nom);
        else e("\tmovq V%d_%s(%%rip), %%rax", unite, resultat->nom);
    }
    if (!genre_unite) { e("\tmovq $0, %%rdi"); appelle("f77_arret"); }
    e("\tmovq %%rbp, %%rsp");
    e("\tpopq %%rbp");
    e("\tret");
}
static void ferme_unite(void)
{
    if (nbloc) { nbloc = 0; erreur("bloc IF ou DO non ferme"); }
    retour();
    e("\t.data");
    e("\t.balign 8");
    for (struct sym *s = syms; s; s = s->suivant) {
        if (s->constante || s->common_) continue;
        e("V%d_%s:", unite, s->nom);
        if (s->arg) { e("\t.quad 0"); continue; }
        if (s->data) fputs(s->data, asmf);
        else e("\t.zero %ld", elements(s) * (s->type == T_CAR ? s->lon : 8));
        e("\t.balign 8");
    }
    if (formats) fwrite(formats, 1, lformats, asmf);
    free(formats); formats = NULL; lformats = 0;
    e("\t.balign 8");
    unite = -unite;                                     /* plus d'unite ouverte */
}
static void ferme_boucle(void)
{
    struct bloc *b = &blocs[--nbloc];
    struct sym *v = b->var;
    if (b->genre == 'w') {
        e("\tjmp L%ld", b->l1);
        e("L%ld:", b->l2);
        return;
    }
    struct noeud *nv = noeud(N_VAR, v->type);
    nv->s = v;
    if (v->type == T_INT) { adresse(nv); e("\tmovq T%ld(%%rip), %%rdx", b->l3); e("\taddq %%rdx, (%%rax)"); }
    else { adresse(nv); e("\tmovsd (%%rax), %%xmm0"); e("\taddsd T%ld(%%rip), %%xmm0", b->l3); e("\tmovsd %%xmm0, (%%rax)"); }
    e("\tjmp L%ld", b->l1);
    e("L%ld:", b->l2);
}
static void boucle(void)
{
    struct bloc b = { 'd', 0, 0, 0, NULL, "" };
    if (j[pos].g == J_ENT) { snprintf(b.etiquette, sizeof b.etiquette, "%s", j[pos++].t); prend(","); }
    if (nbloc >= 32) erreur("trop de blocs imbriques");
    if (prend("while")) {
        b.genre = 'w'; b.l1 = ++etiquettes; b.l2 = ++etiquettes;
        e("L%ld:", b.l1);
        veut("(");
        struct noeud *c = expression();
        veut(")");
        if (c->type != T_LOG) erreur("condition non logique");
        code(c);
        e("\tcmpq $0, %%rax");
        e("\tje L%ld", b.l2);
        blocs[nbloc++] = b;
        return;
    }
    struct sym *v = variable(veut_nom());
    if (v->ndim || v->type >= T_LOG) erreur("variable de boucle");
    veut("=");
    struct noeud *de = expression(), *a, *pas = NULL;
    veut(",");
    a = expression();
    if (prend(",")) pas = expression();
    if (!pas) pas = noeud(N_ENT, T_INT), pas->ent = 1;
    int tpas = ++temporaires, compte = ++temporaires;
    valeur(pas, v->type);
    if (v->type == T_INT) e("\tmovq %%rax, T%d(%%rip)", tpas); else e("\tmovsd %%xmm0, T%d(%%rip)", tpas);
    struct noeud *nv = noeud(N_VAR, v->type), *np = noeud(N_BIN, v->type), *nd = noeud(N_BIN, v->type);
    nv->s = v;
    /* nombre de tours = (fin - debut + pas) / pas */
    nd->ent = '-'; nd->a[0] = a; nd->a[1] = de;
    np->ent = '+'; np->a[0] = nd; np->a[1] = pas;
    nd->type = a->type == T_REEL || de->type == T_REEL ? T_REEL : T_INT;
    np->type = nd->type == T_REEL || pas->type == T_REEL ? T_REEL : T_INT;
    struct noeud *q = noeud(N_BIN, np->type);
    q->ent = '/'; q->a[0] = np; q->a[1] = pas;
    valeur(q, T_INT);
    e("\tmovq %%rax, T%d(%%rip)", compte);
    affecte(nv, de);
    b.l1 = ++etiquettes; b.l2 = ++etiquettes; b.l3 = tpas; b.var = v;
    e("L%ld:", b.l1);
    e("\tcmpq $0, T%d(%%rip)", compte);
    e("\tjle L%ld", b.l2);
    e("\tsubq $1, T%d(%%rip)", compte);
    blocs[nbloc++] = b;
}
static struct noeud *condition(void)
{
    veut("(");
    struct noeud *c = expression();
    veut(")");
    return c;
}
static void instruction(void);
static void si(void)
{
    struct noeud *c = condition();
    if (j[pos].g == J_ENT) {                             /* IF arithmetique */
        if (c->type >= T_LOG) erreur("IF arithmetique sur un nombre");
        valeur(c, c->type);
        const char *neg = veut_etiquette(); veut(",");
        const char *nul = veut_etiquette(); veut(",");
        const char *pos_ = veut_etiquette();
        if (c->type == T_INT) { e("\tcmpq $0, %%rax"); saut("jl", neg); saut("je", nul); }
        else { e("\tmovq $0, %%rax"); e("\tmovq %%rax, %%xmm1"); e("\tucomisd %%xmm1, %%xmm0"); saut("jb", neg); saut("je", nul); }
        saut("jmp", pos_);
        return;
    }
    if (c->type != T_LOG) erreur("condition non logique");
    code(c);
    e("\tcmpq $0, %%rax");
    if (prend("then")) {
        if (nbloc >= 32) erreur("trop de blocs imbriques");
        struct bloc b = { 'i', ++etiquettes, ++etiquettes, 0, NULL, "" };
        e("\tje L%ld", b.l1);
        blocs[nbloc++] = b;
        return;
    }
    long fin = ++etiquettes;
    e("\tje L%ld", fin);
    if (est("if") || est("do")) erreur("IF ou DO apres un IF logique");
    instruction();
    e("L%ld:", fin);
}
static void sinon(int avec_si)
{
    if (!nbloc || blocs[nbloc - 1].genre != 'i' || !blocs[nbloc - 1].l1) erreur("ELSE sans IF");
    struct bloc *b = &blocs[nbloc - 1];
    e("\tjmp L%ld", b->l2);
    e("L%ld:", b->l1);
    b->l1 = 0;
    if (avec_si) {
        struct noeud *c = condition();
        veut("then");
        if (c->type != T_LOG) erreur("condition non logique");
        b->l1 = ++etiquettes;
        code(c);
        e("\tcmpq $0, %%rax");
        e("\tje L%ld", b->l1);
    }
}
static void fin_si(void)
{
    if (!nbloc || blocs[nbloc - 1].genre != 'i') erreur("END IF sans IF");
    struct bloc *b = &blocs[--nbloc];
    if (b->l1) e("L%ld:", b->l1);
    e("L%ld:", b->l2);
}
static void instruction(void)
{
    /* une affectation : nom = ... ou nom(...) = ... */
    if (j[pos].g == J_NOM) {
        int k = pos + 1;
        if (!strcmp(j[k].t, "(")) {
            int n = 0;
            for (; k < nj; k++) {
                if (!strcmp(j[k].t, "(") && j[k].g == J_OP) n++;
                if (!strcmp(j[k].t, ")") && j[k].g == J_OP && !--n) { k++; break; }
            }
        }
        if (j[k].g == J_OP && !strcmp(j[k].t, "=")) {
            const char *nom = veut_nom();
            struct sym *s = variable(nom);
            if (est("(") && !s->ndim) erreur("%s n'est pas un tableau", nom);
            struct noeud *v = designe(nom);
            veut("=");
            affecte(v, expression());
            return;
        }
    }
    if (prend("continue")) return;
    if (prend("call")) {
        const char *nom = veut_nom();
        struct noeud *a[20];
        int n = est("(") ? arguments(a, 20) : 0;
        sous_programme(nom, a, n);
        return;
    }
    if (prend("return")) { retour(); return; }
    if (prend("stop")) {
        if (j[pos].g == J_CHAINE) { code(primaire()); e("\tmovq %%rax, %%rdi"); }
        else { e("\tmovq $0, %%rdi"); if (j[pos].g == J_ENT) pos++; }
        appelle("f77_arret");
        return;
    }
    if (prend("goto") || (est("go") && !strcmp(j[pos + 1].t, "to") && (pos += 2))) {
        if (prend("(")) {                                 /* GOTO calcule */
            const char *l[64];
            int n = 0;
            do { if (n >= 64) erreur("trop d'etiquettes"); l[n++] = veut_etiquette(); } while (prend(","));
            veut(")");
            prend(",");
            valeur(expression(), T_INT);
            for (int i = 0; i < n; i++) { e("\tcmpq $%d, %%rax", i + 1); saut("je", l[i]); }
        } else saut("jmp", veut_etiquette());
        return;
    }
    if (prend("if")) { si(); return; }
    if (prend("elseif")) { sinon(1); return; }
    if (prend("else")) { if (prend("if")) sinon(1); else sinon(0); return; }
    if (prend("endif")) { fin_si(); return; }
    if (prend("enddo")) goto finboucle;
    if (prend("do")) { boucle(); return; }
    if (prend("print")) { ecriture(1); return; }
    if (prend("write")) { ecriture(0); return; }
    if (prend("read")) { lecture(); return; }
    if (est("end")) {
        pos++;
        if (prend("if")) { fin_si(); return; }
        if (prend("do")) goto finboucle;
    }
    erreur("instruction inconnue : %s", j[pos].t);
finboucle:
    if (!nbloc || (blocs[nbloc - 1].genre != 'd' && blocs[nbloc - 1].genre != 'w') || *blocs[nbloc - 1].etiquette) erreur("END DO sans DO");
    ferme_boucle();
}
/* un type en tete : 0 si ce n'en est pas un */
static int un_type(int *type, int *lon)
{
    *lon = 1;
    if (prend("integer")) *type = T_INT;
    else if (prend("real")) *type = T_REEL;
    else if (prend("logical")) *type = T_LOG;
    else if (prend("doubleprecision")) *type = T_REEL;
    else if (est("double") && !strcmp(j[pos + 1].t, "precision")) pos += 2, *type = T_REEL;
    else if (prend("character")) {
        *type = T_CAR;
        if (prend("*")) {
            int par = prend("(");
            if (j[pos].g != J_ENT) erreur("longueur de CHARACTER constante attendue");
            *lon = atoi(j[pos++].t);
            if (par) veut(")");
        }
        return 1;
    } else return 0;
    if (prend("*")) pos++;                               /* real*8 : deja en double */
    return 1;
}
static void une_instruction(char *texte, const char *etiquette)
{
    decoupe(texte);
    if (!nj) return;
    int type, lon, ouverte = unite > 0;
    int a_un_type = 0, depart = pos;
    if (un_type(&type, &lon)) a_un_type = 1;
    if (est("program") || est("subroutine") || est("function")) {
        int genre = est("program") ? 0 : est("subroutine") ? 1 : 2;
        pos++;
        if (ouverte) erreur("END manquant avant une nouvelle unite");
        if (unite < 0) unite = -unite;
        ouvre(veut_nom(), genre);
        if (genre == 2) {
            resultat = cree(nom_unite);
            if (a_un_type) resultat->type = type, resultat->declare = 1;
        }
        parametres();
        return;
    }
    if (!ouverte) {                                      /* programme principal sans PROGRAM */
        if (unite < 0) unite = -unite;
        ouvre("principal", 0);
    }
    if (a_un_type) { declare(type, lon); goto fin; }
    pos = depart;
    if (*etiquette) {
        e("U%d_%s:", unite, etiquette);
    }
    if (est("end") && nj == 1) { ferme_unite(); return; }
    if (prend("implicit")) { if (prend("none")) implicite_aucun = 1; else erreur("seul IMPLICIT NONE est traite"); }
    else if (prend("dimension")) {
        do { struct sym *s = variable(veut_nom()); veut("("); dimensions(s); } while (prend(","));
    } else if (prend("parameter")) {
        veut("(");
        do {
            struct sym *s = variable(veut_nom());
            veut("=");
            struct noeud *x = expression();
            long v;
            if (s->type == T_INT && constante(x, &v)) x = noeud(N_ENT, T_INT), x->ent = v;
            else if (x->op == N_REEL && s->type == T_REEL) ;
            else if (x->op == N_ENT && s->type == T_REEL) { double d = x->ent; x = noeud(N_REEL, T_REEL); x->reel = d; }
            else if (x->op != N_TEXTE && x->op != N_LOG) erreur("PARAMETER : constante attendue");
            s->constante = 1; s->valeur = x;
        } while (prend(","));
        veut(")");
    } else if (prend("common")) bloc_common();
    else if (prend("data")) donnees();
    else if (prend("external") || prend("intrinsic") || prend("save")) pos = nj;
    else if (est("format") && !strcmp(j[pos + 1].t, "(")) {
        if (!*etiquette) erreur("FORMAT sans etiquette");
        const char *d = strchr(texte, '(');
        char l[48];
        snprintf(l, sizeof l, "F%d_%s", unite, etiquette);
        texte_dans_data(l, d);
        return;
    } else {
        instruction();
        if (*etiquette)                                  /* la derniere instruction d'un DO etiquete */
            while (nbloc && !strcmp(blocs[nbloc - 1].etiquette, etiquette)) ferme_boucle();
    }
fin:
    if (j[pos].g != J_FIN) erreur("texte en trop : %s", j[pos].t);
}

/* ---------- lignes du source (format fixe, ou libre si la colonne ne convient pas) ---------- */
static char tampon[4096], etiq[8];
static int ligne_tampon, ligne_lue;
static void traite(void)
{
    if (!*tampon && !*etiq) return;
    int courante = ligne_lue;
    ligne_no = ligne_tampon;
    if (!setjmp(reprise)) une_instruction(tampon, etiq);
    ligne_no = courante;
    *tampon = *etiq = 0;
}
int f77_compile(FILE *f, const char *nom)
{
    fichier = nom;
    char *l = NULL;
    size_t n = 0;
    ligne_lue = 0;
    int avant = erreurs;
    if (unite > 0) unite = -unite;
    while (getline(&l, &n, f) >= 0) {
        ligne_lue++;
        l[strcspn(l, "\r\n")] = 0;
        if (*l == 'c' || *l == 'C' || *l == '*' || *l == '#') { if (!l[1] || isspace((unsigned char)l[1]) || *l != 'c') continue; }
        const char *p = l;
        while (*p == ' ' || *p == '\t') p++;
        if (!*p || *p == '!') continue;
        int colonnes = p - l;
        if (colonnes == 5 && !strchr(l, '\t') && *p != '0') {           /* colonne 6 : suite */
            if (strlen(tampon) + strlen(p + 1) + 1 < sizeof tampon) strcat(tampon, p + 1);
            continue;
        }
        if (*p == '&') { if (strlen(tampon) + strlen(p + 1) + 1 < sizeof tampon) strcat(tampon, p + 1); continue; }
        traite();
        ligne_tampon = ligne_lue;
        if (isdigit((unsigned char)*p)) {
            int k = 0;
            while (isdigit((unsigned char)*p) && k < 5) etiq[k++] = *p++;
            etiq[k] = 0;
        }
        snprintf(tampon, sizeof tampon, "%s", p);
    }
    traite();
    if (unite > 0) {
        dprintf(2, "%s:%d: END manquant\n", nom, ligne_lue);
        erreurs++;
        if (!setjmp(reprise)) ferme_unite();
    }
    free(l);
    return erreurs - avant;
}
int f77_termine(void)
{
    e("\t.data");
    for (int c = 0; c < ncommun; c++) {
        e("\t.balign 8");
        e("C_%s:", communs[c].nom);
        e("\t.zero %ld", communs[c].taille);
    }
    for (int t = 1; t <= temporaires; t++) { e("\t.balign 8"); e("T%d:", t); e("\t.quad 0"); }
    return erreurs;
}
