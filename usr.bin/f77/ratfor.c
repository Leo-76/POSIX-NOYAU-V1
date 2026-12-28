/* ratfor : traduit du Ratfor (blocs { }, if/else, while, for, repeat/until, do, break, next, commentaires #)
   en Fortran pour f77. */
#include "f77.h"

static const char *p;
static FILE *s_;
static const char *nom_;
static int ligne_, erreurs_, etiquette_, niveau;
static struct { int suite, fin; } boucles[32];

static void erreur(const char *m) { dprintf(2, "%s:%d: %s\n", nom_, ligne_, m); erreurs_++; p += strlen(p); }
static void blancs(void)          /* blancs, fins de ligne, points-virgules et commentaires */
{
    for (;;) {
        if (*p == '#') while (*p && *p != '\n') p++;
        else if (*p == '\n') ligne_++, p++;
        else if (*p == ' ' || *p == '\t' || *p == ';' || *p == '\r') p++;
        else return;
    }
}
static int mot_est(const char *m)
{
    blancs();
    size_t n = strlen(m);
    if (strncmp(p, m, n) || isalnum((unsigned char)p[n]) || p[n] == '_') return 0;
    const char *q = p + n;
    while (*q == ' ') q++;
    if (*q == '=' && q[1] != '=') return 0;              /* une variable de ce nom */
    p += n;
    return 1;
}
/* les comparaisons et les operateurs logiques en notation Fortran */
static void ajoute(char *t, size_t *k, size_t max, const char *m)
{
    for (; *m && *k < max - 1; m++) t[(*k)++] = *m;
}
/* lit jusqu'a la fin de l'instruction (ou, si fermante, jusqu'au ')' ou ';' de niveau 0) */
static void texte(char *t, size_t max, int dans_parentheses)
{
    static const struct { const char *de, *vers; } ops[] = { { ">=", ".ge." }, { "<=", ".le." }, { "==", ".eq." }, { "!=", ".ne." },
        { "&&", ".and." }, { "||", ".or." }, { ">", ".gt." }, { "<", ".lt." }, { "&", ".and." }, { "|", ".or." }, { "!", ".not." } };
    size_t k = 0;
    int par = 0;
    while (*p) {
        if (*p == '\'' || *p == '"') {
            char q = *p, c[2] = { *p++, 0 };
            ajoute(t, &k, max, c);
            while (*p && *p != q && *p != '\n') c[0] = *p++, ajoute(t, &k, max, c);
            if (*p == q) c[0] = *p++, ajoute(t, &k, max, c);
            continue;
        }
        if (*p == '#') { while (*p && *p != '\n') p++; continue; }
        if (!par && dans_parentheses && (*p == ')' || *p == ';')) break;
        if (!dans_parentheses && !par && (*p == ';' || *p == '}' || *p == '{')) break;
        if (*p == '\n') {
            ligne_++; p++;
            size_t u = k;
            while (u && t[u - 1] == ' ') u--;
            if (dans_parentheses || par || (u && strchr(",+-*/(&|=.", t[u - 1]) && !(t[u - 1] == '.' && u > 1 && isdigit((unsigned char)t[u - 2])))) continue;
            ligne_--; p--;
            break;
        }
        if (*p == '(') par++;
        if (*p == ')') par--;
        size_t i = 0;
        while (i < sizeof ops / sizeof *ops && strncmp(p, ops[i].de, strlen(ops[i].de))) i++;
        if (i < sizeof ops / sizeof *ops) { ajoute(t, &k, max, ops[i].vers); p += strlen(ops[i].de); continue; }
        char c[2] = { *p == '\t' ? ' ' : *p, 0 };
        ajoute(t, &k, max, c);
        p++;
    }
    while (k && (t[k - 1] == ' ' || t[k - 1] == '\r')) k--;
    t[k] = 0;
}
static void sort(const char *t) { fprintf(s_, "      %s\n", t); }
static void marque(int n) { fprintf(s_, "%-5d continue\n", n); }
static void aller(int n) { fprintf(s_, "      goto %d\n", n); }
static int condition(char *t, size_t max)
{
    blancs();
    if (*p != '(') { erreur("( attendue"); return 0; }
    p++;
    texte(t, max, 1);
    if (*p != ')') { erreur(") attendue"); return 0; }
    p++;
    return 1;
}
static void instruction(void);
static void corps(int suite, int fin)
{
    if (niveau >= 32) { erreur("trop de boucles imbriquees"); return; }
    boucles[niveau].suite = suite; boucles[niveau++].fin = fin;
    instruction();
    niveau--;
}
static void instruction(void)
{
    char t[1024], u[1100];
    blancs();
    if (!*p) return;
    if (*p == '{') {
        p++;
        for (;;) {
            blancs();
            if (*p == '}') { p++; return; }
            if (!*p) { erreur("} manquante"); return; }
            instruction();
        }
    }
    if (*p == '}') { erreur("} en trop"); return; }
    if (isdigit((unsigned char)*p)) {                    /* une etiquette du programmeur */
        int k = 0;
        char et[8];
        while (isdigit((unsigned char)*p) && k < 5) et[k++] = *p++;
        et[k] = 0;
        while (*p == ' ' || *p == ':') p++;
        texte(t, sizeof t, 0);
        fprintf(s_, "%-5s %s\n", et, *t ? t : "continue");
        return;
    }
    if (mot_est("if")) {
        if (!condition(t, sizeof t)) return;
        snprintf(u, sizeof u, "if (%s) then", t);
        sort(u);
        instruction();
        if (mot_est("else")) { sort("else"); instruction(); }
        sort("endif");
        return;
    }
    if (mot_est("while")) {
        int debut = ++etiquette_, fin = ++etiquette_;
        if (!condition(t, sizeof t)) return;
        marque(debut);
        snprintf(u, sizeof u, "if (.not.(%s)) goto %d", t, fin);
        sort(u);
        corps(debut, fin);
        aller(debut);
        marque(fin);
        return;
    }
    if (mot_est("for")) {
        char c[512], pas[512];
        blancs();
        if (*p != '(') { erreur("( attendue"); return; }
        p++;
        texte(t, sizeof t, 1);
        if (*p == ';') p++;
        texte(c, sizeof c, 1);
        if (*p == ';') p++;
        texte(pas, sizeof pas, 1);
        if (*p != ')') { erreur(") attendue apres for"); return; }
        p++;
        int debut = ++etiquette_, fin = ++etiquette_, suite = ++etiquette_;
        const char *q = t;
        while (*q == ' ') q++;
        if (*q) sort(q);
        marque(debut);
        q = c;
        while (*q == ' ') q++;
        if (*q) { snprintf(u, sizeof u, "if (.not.(%s)) goto %d", q, fin); sort(u); }
        corps(suite, fin);
        marque(suite);
        q = pas;
        while (*q == ' ') q++;
        if (*q) sort(q);
        aller(debut);
        marque(fin);
        return;
    }
    if (mot_est("repeat")) {
        int debut = ++etiquette_, fin = ++etiquette_, suite = ++etiquette_;
        marque(debut);
        corps(suite, fin);
        marque(suite);
        if (mot_est("until")) {
            if (!condition(t, sizeof t)) return;
            snprintf(u, sizeof u, "if (.not.(%s)) goto %d", t, debut);
            sort(u);
        } else aller(debut);
        marque(fin);
        return;
    }
    if (mot_est("do")) {
        int fin = ++etiquette_, suite = ++etiquette_;
        while (*p == ' ') p++;
        texte(t, sizeof t, 0);
        snprintf(u, sizeof u, "do %s", t);
        sort(u);
        corps(suite, fin);
        marque(suite);
        sort("enddo");
        marque(fin);
        return;
    }
    int sortir = mot_est("break");
    if (sortir || mot_est("next")) {
        if (!niveau) erreur("break ou next hors d'une boucle");
        else aller(sortir ? boucles[niveau - 1].fin : boucles[niveau - 1].suite);
        return;
    }
    texte(t, sizeof t, 0);
    if (*t) sort(t);
}
int ratfor_traduit(FILE *entree, FILE *sortie, const char *nom)
{
    char *src = NULL;
    size_t n = 0, cap = 0;
    for (int c; (c = getc(entree)) != EOF; ) {
        if (n + 2 > cap) src = plus(src, cap = cap * 2 + 4096);
        src[n++] = c;
    }
    if (!src) src = plus(NULL, 1);
    src[n] = 0;
    p = src; s_ = sortie; nom_ = nom; ligne_ = 1; erreurs_ = niveau = 0; etiquette_ = 90000;
    for (blancs(); *p; blancs()) instruction();
    free(src);
    return erreurs_;
}
int cmd_ratfor(int ac, char **av)
{
    int i = 1, r = 0;
    do {
        FILE *f = i < ac ? fopen(av[i], "r") : stdin;
        if (!f) { perror(av[i]); r = 1; continue; }
        r |= ratfor_traduit(f, stdout, i < ac ? av[i] : "(entree)") != 0;
        if (f != stdin) fclose(f);
    } while (++i < ac);
    return r;
}
