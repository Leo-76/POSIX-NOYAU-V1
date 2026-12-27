/* m4 : traitement de macros */
#include <libc.h>
#include <posix.h>
#include <unistd.h>
#include <sys/wait.h>

typedef struct { char *p; size_t n, cap; } Texte;
static void *mem(void *p, size_t n) { if (!(p = realloc(p, n ? n : 1))) { fputs("m4: memoire insuffisante\n", stderr); exit(1); } return p; }
static char *copie(const char *s) { return strcpy(mem(NULL, strlen(s) + 1), s); }
static void ajoute(Texte *t, const char *s, size_t n)
{
    if (t->n + n + 1 > t->cap) t->p = mem(t->p, t->cap = (t->n + n) * 2 + 32);
    memcpy(t->p + t->n, s, n); t->n += n; t->p[t->n] = 0;
}
static void car(Texte *t, int c) { char x = c; ajoute(t, &x, 1); }
static void chaine(Texte *t, const char *s) { ajoute(t, s, strlen(s)); }

/* ---------- entrees : fichiers et texte remis en lecture ---------- */
static Texte retour;                /* pile des caracteres remis, le prochain au sommet */
static FILE *entrees[32];
static char *noms[32];
static int lignes[32], niveau = -1, statut;
static void remets(const char *s)
{
    for (size_t n = strlen(s); n; n--) car(&retour, s[n - 1]);
}
static Texte attente[64];           /* m4wrap */
static int nattente;
static int lit(void)
{
    if (retour.n) return (unsigned char)retour.p[--retour.n];
    while (niveau >= 0) {
        int c = getc(entrees[niveau]);
        if (c != EOF) { if (c == '\n') lignes[niveau]++; return c; }
        if (entrees[niveau] != stdin) fclose(entrees[niveau]);
        niveau--;
    }
    return EOF;
}
static void rends(int c) { if (c != EOF) car(&retour, c); }
static int ouvre(const char *nom)
{
    FILE *f = !strcmp(nom, "-") ? stdin : fopen(nom, "r");
    if (!f || niveau >= 31) return -1;
    entrees[++niveau] = f; noms[niveau] = copie(nom); lignes[niveau] = 1;
    return 0;
}

/* ---------- definitions ---------- */
typedef struct def { char *texte; int interne; struct def *dessous; } Def;
typedef struct nom { char *nom; Def *def; int trace; struct nom *s; } Nom;
#define NT 509
static Nom *table[NT];
static int tout_trace;
static Nom *cherche(const char *n, int cree)
{
    unsigned h = 0;
    for (const char *p = n; *p; p++) h = h * 31 + (unsigned char)*p;
    for (Nom *x = table[h % NT]; x; x = x->s) if (!strcmp(x->nom, n)) return x;
    if (!cree) return NULL;
    Nom *x = mem(NULL, sizeof *x);
    *x = (Nom){ copie(n), NULL, 0, table[h % NT] };
    return table[h % NT] = x;
}
static void depile(Nom *x) { Def *d = x->def; x->def = d->dessous; free(d->texte); free(d); }
static void definis(const char *n, const char *texte, int interne, int empile)
{
    Nom *x = cherche(n, 1);
    if (!empile && x->def) depile(x);
    Def *d = mem(NULL, sizeof *d);
    *d = (Def){ copie(texte), interne, x->def };
    x->def = d;
}

/* ---------- sorties : deroutements ---------- */
static Texte deroute[10];
static int courant, synchro, debut_de_ligne = 1, ligne_sortie = 0;
static char *fichier_sortie;
static void emets(const char *s, size_t n)
{
    if (courant < 0) return;
    if (courant > 0) { ajoute(&deroute[courant], s, n); return; }
    for (size_t i = 0; i < n; i++) {
        if (synchro && debut_de_ligne && niveau >= 0) {
            int l = lignes[niveau] - (s[i] == '\n');
            if (!fichier_sortie || strcmp(fichier_sortie, noms[niveau])) {
                printf("#line %d \"%s\"\n", l, noms[niveau]);
                free(fichier_sortie); fichier_sortie = copie(noms[niveau]);
            } else if (l != ligne_sortie) printf("#line %d\n", l);
            ligne_sortie = l;
        }
        putchar(s[i]);
        debut_de_ligne = s[i] == '\n';
        if (debut_de_ligne) ligne_sortie++;
    }
}
static void rappelle(int n)
{
    if (n < 1 || n > 9 || n == courant || !deroute[n].n) return;
    size_t l = deroute[n].n;
    deroute[n].n = 0;
    emets(deroute[n].p, l);
}

/* ---------- guillemets et commentaires ---------- */
static char g1[32] = "`", g2[32] = "'", c1[32] = "#", c2[32] = "\n";
/* le premier caractere c est lu : la suite est-elle la marque m ? */
static int marque(int c, const char *m)
{
    if (!*m || c != (unsigned char)*m) return 0;
    size_t i = 1;
    for (; m[i]; i++) {
        int d = lit();
        if (d != (unsigned char)m[i]) { rends(d); while (i > 1) rends((unsigned char)m[--i]); return 0; }
    }
    return 1;
}
static void erreur(const char *fmt, const char *a)
{
    fprintf(stderr, "m4: %s:%d: ", niveau >= 0 ? noms[niveau] : "fin", niveau >= 0 ? lignes[niveau] : 0);
    fprintf(stderr, fmt, a);
    fputc('\n', stderr);
    statut = 1;
}
/* lit une chaine entre guillemets, le guillemet ouvrant etant lu */
static void guillemets(Texte *t)
{
    int prof = 1, c;
    while ((c = lit()) != EOF) {
        if (marque(c, g2)) { if (!--prof) return; chaine(t, g2); }
        else if (marque(c, g1)) { prof++; chaine(t, g1); }
        else car(t, c);
    }
    erreur("%s", "guillemets non fermes");
    exit(1);
}

/* ---------- appels en cours ---------- */
typedef struct appel { Nom *n; Def def; Texte args[65]; int nargs, parentheses, blancs; struct appel *s; } Appel;
static Appel *pile;
static void sors(const char *s, size_t n)
{
    if (pile) ajoute(&pile->args[pile->nargs], s, n);
    else emets(s, n);
}

/* ---------- eval ---------- */
static const char *ev;
static int ev_erreur;
static long expr(int niveau_min);
static void blancs(void) { while (isspace((unsigned char)*ev)) ev++; }
static long facteur(void)
{
    blancs();
    if (*ev == '(') { ev++; long v = expr(1); blancs(); if (*ev == ')') ev++; else ev_erreur = 1; return v; }
    if (*ev == '-') { ev++; return (long)(0 - (unsigned long)facteur()); }
    if (*ev == '+') { ev++; return facteur(); }
    if (*ev == '!') { ev++; return !facteur(); }
    if (*ev == '~') { ev++; return ~facteur(); }
    if (!isdigit((unsigned char)*ev)) { ev_erreur = 1; return 0; }
    char *f;
    long v = (long)strtoul(ev, &f, 0);
    ev = f;
    return v;
}
static const struct { const char *s; int prio; } ops[] = {
    { "**", 11 }, { "||", 1 }, { "&&", 2 }, { "==", 6 }, { "!=", 6 }, { "<=", 7 }, { ">=", 7 }, { "<<", 8 }, { ">>", 8 },
    { "|", 3 }, { "^", 4 }, { "&", 5 }, { "<", 7 }, { ">", 7 }, { "+", 9 }, { "-", 9 }, { "*", 10 }, { "/", 10 }, { "%", 10 } };
static long expr(int min)
{
    long a = facteur();
    for (;;) {
        blancs();
        unsigned k = 0;
        while (k < sizeof ops / sizeof *ops && strncmp(ev, ops[k].s, strlen(ops[k].s))) k++;
        if (k == sizeof ops / sizeof *ops || ops[k].prio < min) return a;
        ev += strlen(ops[k].s);
        const char *o = ops[k].s;
        long b = expr(ops[k].prio + (ops[k].prio != 11));
        unsigned long x = a, y = b;
        if (!strcmp(o, "**")) { long r = 1; if (b < 0) ev_erreur = 1; for (long i = 0; i < b && i < 64; i++) r = (long)((unsigned long)r * x); a = r; }
        else if (!strcmp(o, "||")) a = a || b; else if (!strcmp(o, "&&")) a = a && b;
        else if (!strcmp(o, "==")) a = a == b; else if (!strcmp(o, "!=")) a = a != b;
        else if (!strcmp(o, "<=")) a = a <= b; else if (!strcmp(o, ">=")) a = a >= b;
        else if (!strcmp(o, "<<")) a = (long)(x << (y & 63)); else if (!strcmp(o, ">>")) a = a >> (y & 63);
        else if (*o == '|') a |= b; else if (*o == '^') a ^= b; else if (*o == '&') a &= b;
        else if (*o == '<') a = a < b; else if (*o == '>') a = a > b;
        else if (*o == '+') a = (long)(x + y); else if (*o == '-') a = (long)(x - y); else if (*o == '*') a = (long)(x * y);
        else if (!b) { erreur("%s", "division par zero"); ev_erreur = 1; return 0; }
        else if (b == -1) a = *o == '/' ? (long)(0 - x) : 0;
        else a = *o == '/' ? a / b : a % b;
    }
}

/* ---------- macros internes ---------- */
enum { B_AUCUNE, B_CHANGECOM, B_CHANGEQUOTE, B_DECR, B_DEFINE, B_DEFN, B_DIVERT, B_DIVNUM, B_DNL, B_DUMPDEF, B_ERRPRINT, B_EVAL, B_IFDEF, B_IFELSE,
    B_INCLUDE, B_INCR, B_INDEX, B_LEN, B_M4EXIT, B_M4WRAP, B_MAKETEMP, B_MKSTEMP, B_POPDEF, B_PUSHDEF, B_SHIFT, B_SINCLUDE, B_SUBSTR, B_SYSCMD,
    B_SYSVAL, B_TRACEOFF, B_TRACEON, B_TRANSLIT, B_UNDEFINE, B_UNDIVERT, B_N };
static const char *internes[B_N] = { "", "changecom", "changequote", "decr", "define", "defn", "divert", "divnum", "dnl", "dumpdef", "errprint", "eval",
    "ifdef", "ifelse", "include", "incr", "index", "len", "m4exit", "m4wrap", "maketemp", "mkstemp", "popdef", "pushdef", "shift", "sinclude",
    "substr", "syscmd", "sysval", "traceoff", "traceon", "translit", "undefine", "undivert" };
static int dernier_statut;
static void nombre(long v) { char t[32]; snprintf(t, sizeof t, "%ld", v); remets(t); }
static void cite(Texte *t, const char *s) { chaine(t, g1); chaine(t, s); chaine(t, g2); }
static void execute(int b, Texte *a, int n)
{
#define A(i) ((i) <= n && a[i].p ? a[i].p : "")
    switch (b) {
    case B_DEFINE: case B_PUSHDEF: {
        if (n < 1) return;
        const char *t = A(2);
        int interne = 0;
        if (t[0] == '\001') { interne = atoi(t + 1); t = ""; }          /* resultat de defn */
        definis(A(1), t, interne, b == B_PUSHDEF);
        return;
    }
    case B_UNDEFINE: case B_POPDEF:
        for (int i = 1; i <= n; i++) {
            Nom *x = cherche(A(i), 0);
            if (!x) continue;
            while (x->def) { depile(x); if (b == B_POPDEF) break; }
        }
        return;
    case B_DEFN: {
        Texte t = { 0 };
        ajoute(&t, "", 0);
        for (int i = 1; i <= n; i++) {
            Nom *x = cherche(A(i), 0);
            if (!x || !x->def) continue;
            if (x->def->interne) { char m[16]; snprintf(m, sizeof m, "\001%d", x->def->interne); chaine(&t, m); }
            else cite(&t, x->def->texte);
        }
        remets(t.p); free(t.p);
        return;
    }
    case B_IFDEF: { if (n < 2) return; Nom *x = cherche(A(1), 0); remets(x && x->def ? A(2) : A(3)); return; }
    case B_IFELSE:
        for (int i = 1; n - i + 1 >= 3; i += 3) {
            int reste = n - i + 1;
            if (!strcmp(A(i), A(i + 1))) { remets(A(i + 2)); return; }
            if (reste < 6) { if (reste >= 4) remets(A(i + 3)); return; }
        }
        return;
    case B_SHIFT: {
        Texte t = { 0 };
        ajoute(&t, "", 0);
        for (int i = 2; i <= n; i++) { if (i > 2) car(&t, ','); cite(&t, A(i)); }
        remets(t.p); free(t.p);
        return;
    }
    case B_CHANGEQUOTE:
        if (!n) { strcpy(g1, "`"); strcpy(g2, "'"); return; }
        snprintf(g1, sizeof g1, "%s", A(1)); snprintf(g2, sizeof g2, "%s", *A(2) ? A(2) : "'");
        return;
    case B_CHANGECOM:
        if (!n) { *c1 = 0; return; }
        snprintf(c1, sizeof c1, "%s", A(1)); snprintf(c2, sizeof c2, "%s", *A(2) ? A(2) : "\n");
        return;
    case B_INCR: case B_DECR: nombre(strtol(A(1), NULL, 10) + (b == B_INCR ? 1 : -1)); return;
    case B_EVAL: {
        ev = A(1); ev_erreur = 0;
        long v = expr(1);
        blancs();
        if (ev_erreur || *ev) { erreur("expression incorrecte : %s", A(1)); return; }
        int base = n >= 2 && *A(2) ? atoi(A(2)) : 10, large = n >= 3 ? atoi(A(3)) : 0;
        if (base < 2 || base > 36) { erreur("base incorrecte : %s", A(2)); return; }
        char t[80], r[600];
        int l = 0, p = 0;
        unsigned long u = v < 0 ? 0 - (unsigned long)v : (unsigned long)v;
        do t[l++] = "0123456789abcdefghijklmnopqrstuvwxyz"[u % base]; while (u /= base);
        if (v < 0) r[p++] = '-';
        for (int i = l; i < large && p < 500; i++) r[p++] = '0';
        while (l) r[p++] = t[--l];
        r[p] = 0;
        remets(r);
        return;
    }
    case B_LEN: nombre(strlen(A(1))); return;
    case B_INDEX: { if (n < 2) return; const char *t = strstr(A(1), A(2)); nombre(t ? t - A(1) : -1); return; }
    case B_SUBSTR: {
        if (n < 2) { remets(A(1)); return; }
        long l = strlen(A(1)), d = strtol(A(2), NULL, 10), k = n >= 3 ? strtol(A(3), NULL, 10) : l;
        if (d < 0 || d >= l || k <= 0) return;
        if (k > l - d) k = l - d;
        char *t = copie(A(1) + d);
        t[k] = 0; remets(t); free(t);
        return;
    }
    case B_TRANSLIT: {
        if (n < 2) { remets(A(1)); return; }
        /* les intervalles a-z sont developpes */
        Texte de = { 0 }, vers = { 0 }, r = { 0 };
        ajoute(&de, "", 0); ajoute(&vers, "", 0); ajoute(&r, "", 0);
        for (int k = 2; k <= 3; k++) {
            Texte *t = k == 2 ? &de : &vers;
            for (const unsigned char *p = (const unsigned char *)A(k); *p; p++)
                if (p[1] == '-' && p[2]) { int fin = p[2], pas = *p <= fin ? 1 : -1; for (int c = *p; c != fin + pas; c += pas) car(t, c); p += 2; }
                else car(t, *p);
        }
        for (const char *p = A(1); *p; p++) {
            const char *q = memchr(de.p, *p, de.n);
            if (!q) car(&r, *p);
            else if ((size_t)(q - de.p) < vers.n) car(&r, vers.p[q - de.p]);
        }
        remets(r.p); free(de.p); free(vers.p); free(r.p);
        return;
    }
    case B_DNL: { int c; while ((c = lit()) != EOF && c != '\n') { } return; }
    case B_DIVERT: courant = n ? atoi(A(1)) : 0; if (courant > 9) courant = -1; return;
    case B_DIVNUM: nombre(courant); return;
    case B_UNDIVERT:
        if (!n) for (int i = 1; i <= 9; i++) rappelle(i);
        else for (int i = 1; i <= n; i++) rappelle(atoi(A(i)));
        return;
    case B_INCLUDE: case B_SINCLUDE:
        if (!n) return;
        if (retour.n) {             /* le texte remis en lecture reste apres le fichier */
            FILE *f = fopen(A(1), "r");
            if (!f) { if (b == B_INCLUDE) erreur("impossible d'ouvrir %s", A(1)); return; }
            Texte t = { 0 };
            ajoute(&t, "", 0);
            int c;
            while ((c = getc(f)) != EOF) car(&t, c);
            fclose(f); remets(t.p); free(t.p);
        } else if (ouvre(A(1)) && b == B_INCLUDE) erreur("impossible d'ouvrir %s", A(1));
        return;
    case B_ERRPRINT: for (int i = 1; i <= n; i++) { if (i > 1) fputc(' ', stderr); fputs(A(i), stderr); } return;
    case B_DUMPDEF:
        for (int i = 0; i < (n ? n : NT); i++) {
            for (Nom *x = n ? cherche(A(i + 1), 0) : table[i]; x; x = n ? NULL : x->s) {
                if (!x->def) continue;
                if (x->def->interne) fprintf(stderr, "%s:\t<%s>\n", x->nom, internes[x->def->interne]);
                else fprintf(stderr, "%s:\t%s\n", x->nom, x->def->texte);
            }
        }
        return;
    case B_M4EXIT: fflush(stdout); exit(n ? atoi(A(1)) : statut);
    case B_M4WRAP:
        if (nattente < 64) { attente[nattente] = (Texte){ 0 }; ajoute(&attente[nattente], "", 0); for (int i = 1; i <= n; i++) { if (i > 1) car(&attente[nattente], ' '); chaine(&attente[nattente], A(i)); } nattente++; }
        return;
    case B_MAKETEMP: case B_MKSTEMP: {
        if (!n) return;
        char *t = copie(A(1));
        size_t l = strlen(t), x = l;
        while (x && t[x - 1] == 'X') x--;
        Texte m = { 0 };
        ajoute(&m, t, x);
        chaine(&m, "XXXXXX");
        int f = mkstemp(m.p);
        if (f < 0) erreur("impossible de creer %s", t);
        else { close(f); Texte r = { 0 }; ajoute(&r, "", 0); cite(&r, m.p); remets(r.p); free(r.p); }
        free(t); free(m.p);
        return;
    }
    case B_SYSCMD: { fflush(stdout); int r = system(A(1)); dernier_statut = r == -1 ? 127 : WIFEXITED(r) ? WEXITSTATUS(r) : WTERMSIG(r) << 8; return; }
    case B_SYSVAL: nombre(dernier_statut); return;
    case B_TRACEON: case B_TRACEOFF:
        if (!n) { tout_trace = b == B_TRACEON; if (!tout_trace) for (int i = 0; i < NT; i++) for (Nom *x = table[i]; x; x = x->s) x->trace = 0; }
        for (int i = 1; i <= n; i++) cherche(A(i), 1)->trace = b == B_TRACEON;
        return;
    }
#undef A
}
static void applique(Appel *p)
{
    int n = p->nargs;
    if (tout_trace || p->n->trace) fprintf(stderr, "m4trace: -%s-\n", p->n->nom);
    if (p->def.interne) { execute(p->def.interne, p->args, n); return; }
    Texte r = { 0 };
    ajoute(&r, "", 0);
    for (const char *s = p->def.texte; *s; s++) {
        if (*s != '$') { car(&r, *s); continue; }
        if (isdigit((unsigned char)s[1])) {
            int i = *++s - '0';
            chaine(&r, i == 0 ? p->n->nom : i <= n && p->args[i].p ? p->args[i].p : "");
        } else if (s[1] == '#') { char t[16]; snprintf(t, sizeof t, "%d", n); chaine(&r, t); s++; }
        else if (s[1] == '*' || s[1] == '@') {
            for (int i = 1; i <= n; i++) {
                if (i > 1) car(&r, ',');
                const char *a = p->args[i].p ? p->args[i].p : "";
                if (s[1] == '@') cite(&r, a); else chaine(&r, a);
            }
            s++;
        } else car(&r, '$');
    }
    remets(r.p); free(r.p);
}
/* ces macros ne sont reconnues que suivies d'une parenthese */
static int veut_arguments(int b) { return b != B_AUCUNE && b != B_CHANGECOM && b != B_CHANGEQUOTE && b != B_DIVERT && b != B_DIVNUM && b != B_DNL
    && b != B_DUMPDEF && b != B_M4EXIT && b != B_SHIFT && b != B_SYSVAL && b != B_TRACEOFF && b != B_TRACEON && b != B_UNDIVERT; }
static void libere(Appel *p) { for (int i = 0; i <= 64; i++) free(p->args[i].p); free(p->def.texte); free(p); }
static void traite(void)
{
    int c;
    while ((c = lit()) != EOF) {
        if (pile && pile->blancs) { if (isspace(c)) continue; pile->blancs = 0; }
        if (marque(c, g1)) {
            Texte t = { 0 };
            ajoute(&t, "", 0);
            guillemets(&t);
            sors(t.p, t.n);
            free(t.p);
        } else if (marque(c, c1)) {
            sors(c1, strlen(c1));
            while ((c = lit()) != EOF) {
                if (marque(c, c2)) { sors(c2, strlen(c2)); break; }
                char x = c;
                sors(&x, 1);
            }
        } else if (isalpha(c) || c == '_') {
            Texte m = { 0 };
            do car(&m, c); while ((c = lit()) != EOF && (isalnum(c) || c == '_'));
            rends(c);
            Nom *x = cherche(m.p, 0);
            int par = 0;
            if (x && x->def) { c = lit(); par = c == '('; if (!par) rends(c); }
            if (!x || !x->def || (!par && veut_arguments(x->def->interne))) sors(m.p, m.n);
            else {
                Appel *p = mem(NULL, sizeof *p);
                memset(p, 0, sizeof *p);
                p->n = x; p->def = *x->def; p->def.texte = copie(x->def->texte);
                if (par) { p->nargs = 1; p->blancs = 1; p->s = pile; pile = p; ajoute(&p->args[1], "", 0); }
                else { applique(p); libere(p); }
            }
            free(m.p);
        } else if (pile && c == '(') { pile->parentheses++; sors("(", 1); }
        else if (pile && c == ')') {
            if (pile->parentheses) { pile->parentheses--; sors(")", 1); }
            else { Appel *p = pile; pile = p->s; applique(p); libere(p); }
        } else if (pile && c == ',' && !pile->parentheses) {
            if (pile->nargs < 64) pile->nargs++;
            pile->args[pile->nargs].n = 0;
            ajoute(&pile->args[pile->nargs], "", 0);
            pile->blancs = 1;
        } else if (c == '\001' && pile) {       /* marque d'une macro interne rendue par defn */
            car(&pile->args[pile->nargs], c);
        } else if (c != '\001') { char x = c; sors(&x, 1); }
    }
    if (pile) { erreur("%s", "fin de fichier dans les arguments"); exit(1); }
}
int main(int ac, char **av)
{
    for (int i = 1; i < B_N; i++) definis(internes[i], "", i, 0);
    int i = 1, lu = 0;
    for (; i < ac; i++) {
        char *a = av[i];
        if (a[0] == '-' && a[1] == 's' && !a[2]) synchro = 1;
        else if (a[0] == '-' && (a[1] == 'D' || a[1] == 'U')) {
            char *v = a[2] ? a + 2 : ++i < ac ? av[i] : NULL;
            if (!v) { fputs("usage: m4 [-s] [-D nom[=val]] [-U nom] [fichier ...]\n", stderr); return 2; }
            if (a[1] == 'U') { Nom *x = cherche(v, 0); while (x && x->def) depile(x); }
            else { char *e = strchr(v, '='); if (e) *e = 0; definis(v, e ? e + 1 : "", 0, 0); }
        } else {
            lu = 1;
            if (ouvre(a)) { fprintf(stderr, "m4: impossible d'ouvrir %s\n", a); statut = 1; continue; }
            traite();
        }
    }
    if (!lu && !ouvre("-")) traite();
    while (nattente) {
        /* dans l'ordre des appels a m4wrap */
        Texte t = { 0 };
        ajoute(&t, "", 0);
        for (int k = 0; k < nattente; k++) { chaine(&t, attente[k].p); free(attente[k].p); }
        nattente = 0;
        remets(t.p); free(t.p);
        traite();
    }
    courant = 0;
    for (int k = 1; k <= 9; k++) rappelle(k);
    return fflush(stdout) ? 1 : statut;
}
