/* ---------- infocmp et untic ---------- */
struct ic_opt { int un, longs, largeur; char tri; };
static const char *ic_long(const char *court)
{
    for (unsigned i = 0; i < sizeof __ti_noms / sizeof *__ti_noms; i++) if (!strcmp(__ti_noms[i].court, court)) return __ti_noms[i].long_;
    return court;
}
static int ic_texte(char *d, int cap, const char *s)
{
    int n = 0;
    for (; *s && n < cap - 5; s++) {
        unsigned char c = *s;
        const char *e = c == 27 ? "\\E" : c == '\n' ? "\\n" : c == '\r' ? "\\r" : c == 128 ? "\\0" : c == 127 ? "^?" : c == ' ' ? "\\s" : NULL;
        if (e) n += snprintf(d + n, cap - n, "%s", e);
        else if (c < 32) n += snprintf(d + n, cap - n, "^%c", c + 64);
        else if (c == ',' || c == '\\' || c == '^') n += snprintf(d + n, cap - n, "\\%c", c);
        else if (c > 127) n += snprintf(d + n, cap - n, "\\%03o", c);
        else d[n++] = c;
    }
    d[n] = 0;
    return n;
}
static int ic_rang(int g) { return g == 'b' ? 0 : g == 'n' ? 1 : 2; }
static char ic_tri_courant = 'i';
static int ic_ordre(const void *a, const void *b)
{
    const struct capacite *x = a, *y = b;
    int d = ic_rang(x->type) - ic_rang(y->type);
    if (d) return d;
    return ic_tri_courant == 'l' ? strcmp(ic_long(x->nom), ic_long(y->nom)) : strcmp(x->nom, y->nom);
}
static struct capacite *ic_trouve(TERMINAL *t, const char *nom) { for (int i = 0; i < t->n; i++) if (!strcmp(t->c[i].nom, nom)) return &t->c[i]; return NULL; }
static void ic_champ(const char *texte, const struct ic_opt *o, int *col)
{
    int l = strlen(texte);
    if (o->un) { printf("\t%s\n", texte); return; }
    if (*col && *col + l + 1 > o->largeur) { printf("\n"); *col = 0; }
    if (!*col) { printf("\t%s", texte); *col = 8 + l; }
    else { printf(" %s", texte); *col += l + 1; }
}
static void ic_mot(char *d, int cap, const struct capacite *c, const struct ic_opt *o)
{
    const char *nom = o->longs ? ic_long(c->nom) : c->nom;
    int n = snprintf(d, cap, "%s", nom);
    if (c->type == 'n') n += snprintf(d + n, cap - n, "#%s", c->valeur);
    else if (c->type == 's') { n += snprintf(d + n, cap - n, "="); n += ic_texte(d + n, cap - n - 2, c->valeur); }
    else if (c->type == '@') n += snprintf(d + n, cap - n, "@");
    snprintf(d + n, cap - n, ",");
}
static void ic_decrit(TERMINAL *t, const struct ic_opt *o)
{
    char m[700];
    int col = 0;
    printf("%s,\n", t->noms);
    for (int i = 0; i < t->n; i++) { ic_mot(m, sizeof m, &t->c[i], o); ic_champ(m, o, &col); }
    if (col) printf("\n");
}
static TERMINAL *ic_charge(const char *nom, const char *dossier)
{
    const char *avant = getenv("TERMINFO");
    char *garde = avant ? strdup(avant) : NULL;
    if (dossier) setenv("TERMINFO", dossier, 1);
    TERMINAL *t = __ti_charge(nom);
    if (dossier) { if (garde) setenv("TERMINFO", garde, 1); else unsetenv("TERMINFO"); }
    free(garde);
    if (t) qsort(t->c, t->n, sizeof *t->c, ic_ordre);
    return t;
}
static int fait_infocmp(int ac, char **av)
{
    struct ic_opt o = { 0, 0, 60, 'i' };
    const char *a = NULL, *b = NULL;
    int i = 1, mode = 0;                          /* 'd', 'c', 'n', 'u' ou description */
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *p = av[i] + 1; *p; p++) {
            if (strchr("dcnu", *p)) mode = *p;
            else if (*p == '1') o.un = 1; else if (*p == 'I') o.longs = 0; else if (*p == 'L') o.longs = 1, o.tri = 'l';
            else if (strchr("ABsw", *p)) {
                char l = *p, *v = p[1] ? p + 1 : ++i < ac ? av[i] : NULL;
                if (!v) goto usage;
                if (l == 'A') a = v; else if (l == 'B') b = v; else if (l == 'w') o.largeur = atoi(v); else if (strchr("dil", *v)) o.tri = *v; else goto usage;
                break;
            } else goto usage;
        }
    }
    ic_tri_courant = o.tri;
    int n = ac - i;
    const char *defaut = getenv("TERM") && *getenv("TERM") ? getenv("TERM") : "noyau";
    if (!mode && n >= 2) mode = 'd';
    if (n > 16) goto usage;
    TERMINAL *t[16] = { 0 };
    int nt = n ? n : mode == 'n' ? 2 : 1;
    if ((mode == 'd' || mode == 'c' || mode == 'n') && nt == 1) goto usage;
    for (int k = 0; k < nt; k++) {
        const char *nom = n ? av[i + k] : defaut;
        if (!(t[k] = ic_charge(nom, k ? b : a))) { dprintf(2, "infocmp: %s: terminal inconnu\n", nom); return 1; }
        if (o.tri == 'd') { TERMINAL *x = __ti_charge(nom); if (x) t[k] = x; }          /* ordre de la base */
    }
    if (!mode) { ic_decrit(t[0], &o); return 0; }
    char m[700];
    int col = 0;
    if (mode == 'u') {                            /* la premiere, relativement aux autres */
        printf("%s,\n", t[0]->noms);
        for (int j = 0; j < t[0]->n; j++) {
            struct capacite *x = &t[0]->c[j], *y = NULL;
            for (int k = 1; k < nt && !y; k++) y = ic_trouve(t[k], x->nom);
            if (!y || y->type != x->type || strcmp(y->valeur, x->valeur)) { ic_mot(m, sizeof m, x, &o); ic_champ(m, &o, &col); }
        }
        for (int k = 1; k < nt; k++) for (int j = 0; j < t[k]->n; j++) if (!ic_trouve(t[0], t[k]->c[j].nom)) {
            int deja = 0;
            for (int q = 1; q < k; q++) deja |= ic_trouve(t[q], t[k]->c[j].nom) != NULL;
            if (deja) continue;
            snprintf(m, sizeof m, "%s@,", t[k]->c[j].nom); ic_champ(m, &o, &col);
        }
        for (int k = 1; k < nt; k++) { snprintf(m, sizeof m, "use=%s,", av[i + k]); ic_champ(m, &o, &col); }
        if (col) printf("\n");
        return 0;
    }
    if (mode == 'n') {
        for (unsigned j = 0; j < sizeof __ti_noms / sizeof *__ti_noms; j++) {
            int vu = 0;
            for (int k = 0; k < nt; k++) vu |= ic_trouve(t[k], __ti_noms[j].court) != NULL;
            if (!vu) { snprintf(m, sizeof m, "%s,", o.longs ? __ti_noms[j].long_ : __ti_noms[j].court); ic_champ(m, &o, &col); }
        }
        if (col) printf("\n");
        return 0;
    }
    for (int k = 1; k < nt; k++) {
        const char *na = n ? av[i] : defaut, *nb_ = n ? av[i + k] : defaut;
        printf(mode == 'c' ? "communes a %s et %s\n" : "comparaison de %s et %s\n", na, nb_);
        if (mode == 'c') {
            for (int j = 0; j < t[0]->n; j++) {
                struct capacite *x = &t[0]->c[j], *y = ic_trouve(t[k], x->nom);
                if (y && y->type == x->type && !strcmp(y->valeur, x->valeur) && x->type != '@') { ic_mot(m, sizeof m, x, &o); ic_champ(m, &o, &col); }
            }
            if (col) printf("\n"), col = 0;
            continue;
        }
        for (int q = 0; q < 2; q++) {
            TERMINAL *u = t[q ? k : 0], *v = t[q ? 0 : k];
            for (int j = 0; j < u->n; j++) {
                struct capacite *x = &u->c[j], *y = ic_trouve(v, x->nom);
                if ((q && y) || (y && y->type == x->type && !strcmp(y->valeur, x->valeur))) continue;
                struct capacite *cote[2] = { q ? NULL : x, q ? x : y };
                int genre = x->type;
                printf("\t%s: ", o.longs ? ic_long(x->nom) : x->nom);
                for (int s = 0; s < 2; s++) {                 /* absente : F, -1 ou chaine vide, selon le genre */
                    if (!cote[s]) printf("%s", genre == 'b' ? "F" : genre == 'n' ? "-1" : "''");
                    else if (cote[s]->type == 'b') printf("T");
                    else { ic_texte(m, sizeof m, cote[s]->valeur); printf("'%s'", m); }
                    printf(s ? ".\n" : ", ");
                }
            }
        }
    }
    return 0;
usage:
    dprintf(2, "usage: infocmp [-1] [-I|-L] [-d|-c|-n|-u] [-A dossier] [-B dossier] [-s d|i|l] [-w largeur] [type...]\n");
    return 2;
}
