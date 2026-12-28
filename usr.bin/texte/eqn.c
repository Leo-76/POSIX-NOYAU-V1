/* eqn : les formules entre .EQ et .EN (ou entre les delimiteurs de "delim xy") deviennent du texte sur une ligne.
   x sup 2 -> x^2 ; x sub i -> x_i ; a over b -> a/b ; sqrt x -> sqrt(x) ; sum from a to b ; { } groupent. */
#include "texte.h"

static char ouvre, fermeture, dedans;
static char *mots[512];
static int nm, pos;
static char sortie[4096];

static void ecrit(const char *s) { size_t n = strlen(sortie); snprintf(sortie + n, sizeof sortie - n, "%s", s); }
static void decoupe(const char *s)
{
    while (*s && nm < 512) {
        if (isspace((unsigned char)*s) || *s == '~') { s++; continue; }
        const char *d = s;
        if (*s == '{' || *s == '}') s++;
        else if (*s == '"') { for (s++; *s && *s != '"'; s++) ; if (*s) s++; }
        else while (*s && !strchr(" \t~{}\"", *s)) s++;
        mots[nm++] = strndup(d, s - d);
    }
}
static int suivant_est(const char *m) { return pos < nm && !strcmp(mots[pos], m); }
static void formule(void);
/* un element : mot, groupe, sqrt ou signe nomme ; parentheses s'il contient plusieurs choses */
static void element(int parentheses)
{
    if (pos >= nm) return;
    char *m = mots[pos++];
    if (!strcmp(m, "{")) {
        size_t debut = strlen(sortie);
        while (pos < nm && !suivant_est("}")) formule();
        if (pos < nm) pos++;
        if (parentheses && strlen(sortie + debut) > 1) {
            char t[4096];
            snprintf(t, sizeof t, "(%s)", sortie + debut);
            sortie[debut] = 0;
            ecrit(t);
        }
        return;
    }
    if (!strcmp(m, "sqrt")) { ecrit("sqrt("); element(0); ecrit(")"); return; }
    if (*m == '"') { size_t n = strlen(m); if (n > 1 && m[n - 1] == '"') m[n - 1] = 0; ecrit(m + 1); return; }
    static const char *const noms[][2] = { { "times", "*" }, { "inf", "oo" }, { "infinity", "oo" }, { "int", "integrale" },
        { "sum", "somme" }, { "prod", "produit" }, { "lim", "lim" }, { "approx", "~=" }, { "prime", "'" }, { "cdot", "." } };
    for (size_t i = 0; i < sizeof noms / sizeof *noms; i++) if (!strcmp(m, noms[i][0])) { ecrit(noms[i][1]); return; }
    ecrit(m);
}
static void formule(void)
{
    element(1);
    while (pos < nm) {
        if (suivant_est("sup")) pos++, ecrit("^"), element(1);
        else if (suivant_est("sub")) pos++, ecrit("_"), element(1);
        else if (suivant_est("over")) pos++, ecrit("/"), element(1);
        else if (suivant_est("from")) pos++, ecrit("_"), element(1);
        else if (suivant_est("to")) pos++, ecrit("^"), element(1);
        else break;
    }
}
static const char *traduit(const char *s)
{
    sortie[0] = 0; nm = pos = 0;
    decoupe(s);
    while (pos < nm) {
        if (suivant_est("}")) { pos++; continue; }
        if (sortie[0]) ecrit(" ");
        formule();
    }
    for (int i = 0; i < nm; i++) free(mots[i]);
    return sortie;
}
static void une_ligne(char *s)
{
    if (!strncmp(s, ".EQ", 3)) { dedans = 1; return; }
    if (!strncmp(s, ".EN", 3)) { dedans = 0; return; }
    if (dedans) {
        if (!strncmp(s, "delim ", 6)) {
            if (!strncmp(s + 6, "off", 3)) ouvre = 0;
            else if (s[6] && s[7]) ouvre = s[6], fermeture = s[7];
            return;
        }
        const char *t = traduit(s);
        if (*t) printf(".ce\n%s\n", t);
        return;
    }
    char *d;
    while (ouvre && (d = strchr(s, ouvre))) {
        char *f = strchr(d + 1, fermeture);
        if (!f) break;
        *d = *f = 0;
        printf("%s%s", s, traduit(d + 1));
        s = f + 1;
    }
    puts(s);
}
int cmd_eqn(int ac, char **av)
{
    ouvre = dedans = 0;
    return sur_entrees(ac, av, 1, une_ligne);
}
