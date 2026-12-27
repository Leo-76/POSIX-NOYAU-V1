/* ---------- mouvements ---------- */
static int classe(int c, int gros) { return c == ' ' || c == '\t' || !c ? 0 : gros || isalnum(c) || c == '_' || c > 127 ? 1 : 2; }
static int car(int l, int c) { return c < lon(l) ? (unsigned char)T[l].s[c] : 0; }
static int avance(int *l, int *c)            /* un caractere plus loin ; la fin de ligne compte pour un blanc */
{
    if (*c < lon(*l)) { (*c)++; if (*c < lon(*l)) return 1; if (*l + 1 < nb) return 1; return 1; }
    if (*l + 1 >= nb) return 0;
    (*l)++; *c = 0;
    return 1;
}
static int recule(int *l, int *c)
{
    if (*c > 0) { (*c)--; return 1; }
    if (!*l) return 0;
    (*l)--; *c = lon(*l);
    return 1;
}
static void mot_suivant(int *l, int *c, int gros)
{
    int k = classe(car(*l, *c), gros);
    if (k) while (classe(car(*l, *c), gros) == k && avance(l, c)) { }
    while (!classe(car(*l, *c), gros)) {
        if (!avance(l, c)) return;
        if (*c == 0 && !lon(*l)) return;            /* une ligne vide est un mot */
    }
}
static void mot_precedent(int *l, int *c, int gros)
{
    do { if (!recule(l, c)) return; if (*c == 0 && !lon(*l)) return; } while (!classe(car(*l, *c), gros));
    int k = classe(car(*l, *c), gros);
    while (*c > 0 && classe(car(*l, *c - 1), gros) == k) (*c)--;
}
static void fin_de_mot(int *l, int *c, int gros)
{
    do if (!avance(l, c)) return; while (!classe(car(*l, *c), gros));
    int k = classe(car(*l, *c), gros);
    while (classe(car(*l, *c + 1), gros) == k) (*c)++;
}
static int premier_non_blanc(int l) { int c = 0; while (car(l, c) == ' ' || car(l, c) == '\t') c++; if (c && c >= lon(l)) c--; return c; }
static int debut_phrase(int l, int c)
{
    if (!c && (!lon(l) || !l || !lon(l - 1))) return 1;
    if (!classe(car(l, c), 1)) return 0;
    int a = l, b = c, blancs = 0;
    while (recule(&a, &b)) {
        int x = car(a, b);
        if (!x || x == ' ' || x == '\t') { blancs = 1; if (!lon(a)) return 1; continue; }
        if (x == ')' || x == ']' || x == '"' || x == '\'') continue;
        return blancs && strchr(".!?", x);
    }
    return 1;
}
static int ligne_vide(int l) { return !lon(l) || T[l].s[0] == '{' || T[l].s[0] == '\f'; }
static int paire(int *l, int *c)
{
    static const char *p = "()[]{}";
    int i = *c, x;
    while (i < lon(*l) && !strchr(p, T[*l].s[i])) i++;
    if (i >= lon(*l)) return 0;
    x = T[*l].s[i];
    int k = strchr(p, x) - p, sens = k & 1 ? -1 : 1, y = p[k ^ 1], prof = 0, a = *l, b = i;
    do {
        int z = car(a, b);
        if (z == x) prof++; else if (z == y && !--prof) { *l = a; *c = b; return 1; }
    } while (sens > 0 ? avance(&a, &b) : recule(&a, &b));
    return 0;
}
/* recherche a partir du curseur, pour / ? n N */
static int cherche(const char *m, int *pl, int *pc, int sens)
{
    regex_t r;
    if (compile(&r, m)) return 0;
    int l = *pl;
    for (int k = 0; k <= nb; k++) {
        const char *s = T[l].s; regmatch_t g; int mieux = -1, a = 0;
        while (a <= lon(l) && !regexec(&r, s + a, 1, &g, a ? REG_NOTBOL : 0)) {
            int x = a + g.rm_so;
            if (x < lon(l) || !lon(l)) {
                if (sens > 0 && (k > 0 || x > *pc)) { mieux = x; break; }
                if (sens < 0 && (k > 0 || x < *pc)) mieux = x;
            }
            a = x + 1;
        }
        if (mieux >= 0) { *pl = l; *pc = mieux; regfree(&r); return 1; }
        l += sens;
        if (l >= nb) { if (!o_ws) break; l = 0; dit("la recherche reprend au debut"); }
        if (l < 0) { if (!o_ws) break; l = nb - 1; dit("la recherche reprend a la fin"); }
    }
    regfree(&r);
    refus("motif introuvable");
    return 0;
}
