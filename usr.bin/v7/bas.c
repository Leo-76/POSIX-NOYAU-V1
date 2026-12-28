/* bas : un petit BASIC. Une ligne numerotee est gardee, une autre est executee tout de suite.
   Instructions : print, let, x = ..., input, if ... then, goto, gosub, return, for ... to ... step,
   next, dim, rem, end, list, run, new, load, save, bye. Fonctions : abs atn cos exp int log rnd sin sqr. */
#include "v7outils.h"
#include <math.h>
#include <setjmp.h>

#define NLIGNES 2000
static struct { int num; char *texte; } prog[NLIGNES];
static int nl, courante = -1;                   /* -1 : mode direct */
static struct variable { char nom[8]; double v; double *tab; int taille; } vars[256];
static int nv;
static struct { struct variable *v; double fin, pas; int ligne; const char *reste; } pour[32];
static int npour;
static struct { int ligne; const char *reste; } retours[64];
static int nret;
static const char *p;
static jmp_buf erreur_;
static unsigned long graine = 1;

static void erreur(const char *m)
{
    if (courante >= 0) printf("erreur ligne %d : %s\n", prog[courante].num, m);
    else printf("erreur : %s\n", m);
    longjmp(erreur_, 1);
}
static void blancs(void) { while (*p == ' ' || *p == '\t') p++; }
static int mot(const char *m)
{
    blancs();
    size_t k = strlen(m);
    if (strncasecmp(p, m, k) || (isalpha((unsigned char)m[0]) && isalnum((unsigned char)p[k]))) return 0;
    p += k;
    return 1;
}
static void attend(const char *m) { if (!mot(m)) erreur("syntaxe"); }
static double expr(void);

static struct variable *variable(void)
{
    blancs();
    char nom[8];
    int n = 0;
    if (!isalpha((unsigned char)*p)) erreur("nom attendu");
    while (isalnum((unsigned char)*p)) { if (n < 7) nom[n++] = tolower((unsigned char)*p); p++; }
    nom[n] = 0;
    for (int i = 0; i < nv; i++) if (!strcmp(vars[i].nom, nom)) return &vars[i];
    if (nv == 256) erreur("trop de variables");
    memset(&vars[nv], 0, sizeof vars[nv]);
    strcpy(vars[nv].nom, nom);
    return &vars[nv++];
}
/* la case designee : variable simple ou element de tableau */
static double *case_(void)
{
    struct variable *v = variable();
    if (!mot("(")) return &v->v;
    double i = expr();
    attend(")");
    if (!v->tab) erreur("tableau sans dim");
    if (i < 0 || i >= v->taille) erreur("indice hors du tableau");
    return &v->tab[(int)i];
}
static double atome(void)
{
    blancs();
    if (mot("(")) { double v = expr(); attend(")"); return v; }
    if (mot("-")) return -atome();
    if (isdigit((unsigned char)*p) || *p == '.') { char *f; double v = strtod(p, &f); if (f == p) erreur("nombre"); p = f; return v; }
    static const struct { const char *n; double (*f)(double); } fonctions[] = {
        { "abs", fabs }, { "atn", atan }, { "cos", cos }, { "exp", exp }, { "int", floor }, { "log", log }, { "sin", sin }, { "sqr", sqrt } };
    for (size_t i = 0; i < sizeof fonctions / sizeof *fonctions; i++)
        if (mot(fonctions[i].n)) { attend("("); double v = expr(); attend(")"); return fonctions[i].f(v); }
    if (mot("rnd")) {
        if (mot("(")) { expr(); attend(")"); }
        graine = graine * 1103515245 + 12345;
        return (graine >> 16 & 0x7FFF) / 32768.0;
    }
    return *case_();
}
static double puissance(void) { double v = atome(); while (mot("^")) v = pow(v, atome()); return v; }
static double produit(void)
{
    double v = puissance();
    for (;;) {
        if (mot("*")) v *= puissance();
        else if (mot("/")) { double d = puissance(); if (d == 0) erreur("division par zero"); v /= d; }
        else return v;
    }
}
static double somme(void)
{
    double v = produit();
    for (;;) {
        if (mot("+")) v += produit();
        else if (mot("-")) v -= produit();
        else return v;
    }
}
static double expr(void)
{
    double v = somme();
    for (;;) {
        if (mot("<=")) v = v <= somme();
        else if (mot(">=")) v = v >= somme();
        else if (mot("<>")) v = v != somme();
        else if (mot("=")) v = v == somme();
        else if (mot("<")) v = v < somme();
        else if (mot(">")) v = v > somme();
        else return v;
    }
}
static int cherche(int num)
{
    for (int i = 0; i < nl; i++) if (prog[i].num == num) return i;
    erreur("ligne absente");
    return -1;
}
static void range(int num, const char *t)
{
    int i = 0;
    while (i < nl && prog[i].num < num) i++;
    if (i < nl && prog[i].num == num) {
        free(prog[i].texte);
        memmove(prog + i, prog + i + 1, (nl - i - 1) * sizeof *prog);
        nl--;
    }
    while (*t == ' ') t++;
    if (!*t) return;
    if (nl == NLIGNES) erreur("programme plein");
    memmove(prog + i + 1, prog + i, (nl - i) * sizeof *prog);
    prog[i].num = num; prog[i].texte = strdup(t);
    nl++;
}
static void efface_tout(void)
{
    for (int i = 0; i < nv; i++) free(vars[i].tab);
    nv = npour = nret = 0;
}
static int charge(const char *nom)
{
    FILE *f = fopen(nom, "r");
    if (!f) { perror(nom); return 1; }
    char *t = NULL;
    size_t n = 0;
    while (ligne(f, &t, &n)) {
        char *s;
        long num = strtol(t, &s, 10);
        if (s != t && num > 0) range(num, s);
    }
    fclose(f);
    return 0;
}
static void nom_fichier(char *n, size_t max)
{
    size_t k = 0;
    blancs();
    int guillemet = *p == '"';
    p += guillemet;
    while (*p && *p != '"' && (guillemet || *p != ' ') && k < max - 1) n[k++] = *p++;
    n[k] = 0;
    if (*p == '"') p++;
    if (!k) erreur("nom de fichier attendu");
}
/* execute une instruction. Rend 0 pour continuer, 1 si on a saute (courante et p sont a jour),
   2 pour arreter, 3 pour quitter. */
static int instruction(void)
{
    blancs();
    if (!*p || mot("rem")) { p += strlen(p); return 0; }
    if (mot("print") || mot("?")) {
        int fin = 1;
        blancs();
        while (*p && *p != ':') {
            if (*p == '"') { for (p++; *p && *p != '"'; p++) putchar(*p); if (*p) p++; }
            else printf("%.10g", expr());
            fin = 1;
            if (mot(";")) fin = 0;
            else if (mot(",")) putchar('\t'), fin = 0;
            else break;
            blancs();
        }
        if (fin) putchar('\n');
        return 0;
    }
    if (mot("input") || mot("prompt")) {
        blancs();
        if (*p == '"') { for (p++; *p && *p != '"'; p++) putchar(*p); if (*p) p++; if (!mot(";")) mot(","); }
        else printf("? ");
        fflush(stdout);
        double *c = case_();
        char t[128];
        if (!fgets(t, sizeof t, stdin)) return 3;
        *c = atof(t);
        return 0;
    }
    if (mot("if")) {
        double v = expr();
        attend("then");
        if (!v) { p += strlen(p); return 0; }
        blancs();
        if (isdigit((unsigned char)*p)) { courante = cherche(atoi(p)); p = prog[courante].texte; return 1; }
        return instruction();
    }
    int gosub = mot("gosub");
    if (gosub || mot("goto")) {
        int i = cherche((int)expr());
        if (gosub) { if (nret == 64) erreur("trop de gosub"); retours[nret].ligne = courante; retours[nret++].reste = p; }
        courante = i; p = prog[i].texte;
        return 1;
    }
    if (mot("return")) {
        if (!nret) erreur("return sans gosub");
        courante = retours[--nret].ligne; p = retours[nret].reste;
        return courante < 0 ? 2 : 1;
    }
    if (mot("for")) {
        struct variable *v = variable();
        attend("=");
        v->v = expr();
        attend("to");
        double fin = expr(), pas = mot("step") ? expr() : 1;
        int i = 0;
        while (i < npour && pour[i].v != v) i++;
        if (i == 32) erreur("trop de for");
        pour[i].v = v; pour[i].fin = fin; pour[i].pas = pas; pour[i].ligne = courante; pour[i].reste = p;
        npour = i + 1;
        return 0;
    }
    if (mot("next")) {
        struct variable *v = variable();
        while (npour && pour[npour - 1].v != v) npour--;
        if (!npour) erreur("next sans for");
        int i = npour - 1;
        v->v += pour[i].pas;
        if (pour[i].pas >= 0 ? v->v <= pour[i].fin : v->v >= pour[i].fin) { courante = pour[i].ligne; p = pour[i].reste; return 1; }
        npour--;
        return 0;
    }
    if (mot("dim")) {
        struct variable *v = variable();
        attend("(");
        double n = expr();
        attend(")");
        if (n < 0 || n > 100000) erreur("taille du tableau");
        free(v->tab);
        v->taille = (int)n + 1;
        v->tab = calloc(v->taille, sizeof *v->tab);
        if (!v->tab) erreur("plus de memoire");
        return 0;
    }
    if (mot("end") || mot("stop")) return 2;
    if (mot("bye")) return 3;
    if (mot("list")) { for (int i = 0; i < nl; i++) printf("%d %s\n", prog[i].num, prog[i].texte); return 0; }
    if (mot("new")) { for (int i = 0; i < nl; i++) free(prog[i].texte); nl = 0; efface_tout(); return 2; }
    if (mot("run")) { efface_tout(); if (!nl) return 2; courante = 0; p = prog[0].texte; return 1; }
    if (mot("load")) { char n[256]; nom_fichier(n, sizeof n); charge(n); return 2; }
    if (mot("save")) {
        char n[256];
        nom_fichier(n, sizeof n);
        FILE *f = fopen(n, "w");
        if (!f) erreur("ecriture impossible");
        for (int i = 0; i < nl; i++) fprintf(f, "%d %s\n", prog[i].num, prog[i].texte);
        fclose(f);
        return 0;
    }
    mot("let");
    double *c = case_();
    attend("=");
    *c = expr();
    return 0;
}
static int execute(void)
{
    for (;;) {
        int r = instruction();
        if (r >= 2) return r;
        if (r == 1) continue;
        blancs();
        if (mot(":")) continue;
        if (*p) erreur("fin de ligne attendue");
        if (courante < 0) return 0;
        if (++courante >= nl) return 2;
        p = prog[courante].texte;
    }
}
COMMANDE(bas)
{
    if (ac > 2) { dprintf(2, "usage: bas [programme]\n"); return 2; }
    if (ac == 2) {                                        /* execute le programme puis s'arrete */
        if (charge(av[1])) return 1;
        if (setjmp(erreur_)) return 1;
        if (nl) { courante = 0; p = prog[0].texte; execute(); }
        return 0;
    }
    char *t = NULL;
    size_t n = 0;
    for (;;) {
        if (isatty(0)) printf("> ");
        fflush(stdout);
        if (!ligne(stdin, &t, &n)) return 0;
        courante = -1;
        if (setjmp(erreur_)) continue;
        char *s;
        long num = strtol(t, &s, 10);
        if (s != t && num > 0) { range(num, s); continue; }
        p = t;
        if (execute() == 3) return 0;
    }
}
