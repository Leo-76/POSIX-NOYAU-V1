/* champ n (a partir de 1) : debut et longueur ; sep nul = suites de blancs */
static const char *champ(const char *l, int sep, int n, int *lg)
{
    const char *p = l;
    for (int k = 1; ; k++) {
        if (!sep) while (*p == ' ' || *p == '\t') p++;
        const char *f = p;
        while (*f && (sep ? *f != sep : *f != ' ' && *f != '\t')) f++;
        if (k == n) { *lg = f - p; return p; }
        if (!*f) return NULL;
        p = f + 1;
    }
}
static int cle_join(const char *a, int ca, const char *b, int cb, int sep)
{
    int m = 0, n = 0; const char *x = champ(a, sep, ca, &m), *y = champ(b, sep, cb, &n);
    if (!x) m = 0;
    if (!y) n = 0;
    int k = m < n ? m : n, r = k ? strncmp(x, y, k) : 0;
    return r ? r : m - n;
}
struct joint { int c1, c2, sep; const char *vide; int nf, f[64][2]; };
static void un_champ(const struct joint *j, const char *s, int n, int *deja)
{
    if ((*deja)++) putchar(j->sep ? j->sep : ' ');
    if (!n && j->vide) fputs(j->vide, stdout); else fwrite(s, 1, n, stdout);
}
static void sort_join(const struct joint *j, const char *a, const char *b)
{
    int n = 0, deja = 0;
    const char *cle = champ(a ? a : b, j->sep, a ? j->c1 : j->c2, &n), *c;
    int ncle = cle ? n : 0;
    if (j->nf) {
        for (int k = 0; k < j->nf; k++) {
            const char *l = j->f[k][0] == 1 ? a : b;
            if (!j->f[k][0]) { un_champ(j, cle ? cle : "", ncle, &deja); continue; }
            c = l ? champ(l, j->sep, j->f[k][1], &n) : NULL;
            un_champ(j, c ? c : "", c ? n : 0, &deja);
        }
    } else {
        un_champ(j, cle ? cle : "", ncle, &deja);
        for (int cote = 0; cote < 2; cote++) {
            const char *l = cote ? b : a; int saute = cote ? j->c2 : j->c1;
            if (!l) continue;
            for (int k = 1; (c = champ(l, j->sep, k, &n)); k++) {
                if (!j->sep && !n && !c[0]) break;
                if (k != saute) un_champ(j, c, n, &deja);
            }
        }
    }
    putchar('\n');
}
static int liste_o(struct joint *j, const char *v)
{
    while (*v) {
        if (j->nf == 64) return -1;
        if (*v == '0') j->f[j->nf][0] = 0, v++;
        else if ((*v == '1' || *v == '2') && v[1] == '.' && atoi(v + 2) > 0) {
            j->f[j->nf][0] = *v - '0'; j->f[j->nf][1] = atoi(v + 2);
            for (v += 2; isdigit((unsigned char)*v); v++) { }
        } else return -1;
        j->nf++;
        if (*v == ',' || *v == ' ') v++;
    }
    return 0;
}
static int fait_join(int ac, char **av)
{
    static const char *u = "join [-a n|-v n] [-e chaine] [-o liste] [-t c] [-1 champ] [-2 champ] f1 f2";
    static struct joint j;
    int seuls = 0, appaires = 1, i = 1;
    j.c1 = j.c2 = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        char o = av[i][1], *v = valeur(av[i] + 1, &i, ac, av);
        if (!v) return usage(u);
        if (o == '1') j.c1 = atoi(v); else if (o == '2') j.c2 = atoi(v); else if (o == 't') j.sep = *v;
        else if (o == 'e') j.vide = v;
        else if ((o == 'a' || o == 'v') && (*v == '1' || *v == '2') && !v[1]) { seuls |= 1 << (*v - '1'); if (o == 'v') appaires = 0; }
        else if (o == 'o') {
            if (liste_o(&j, v)) return usage(u);
            while (i + 3 < ac && (av[i + 1][0] == '0' || av[i + 1][1] == '.') && !liste_o(&j, av[i + 1])) i++;
        } else return usage(u);
    }
    if (ac - i != 2 || j.c1 < 1 || j.c2 < 1) return usage(u);
    int c1 = j.c1, c2 = j.c2, sep = j.sep;
    struct lignes a = { 0 }, b = { 0 };
    lit_tout(&a, i + 1, av, i); lit_tout(&b, ac, av, i + 1);
    int x = 0, y = 0;
    while (x < a.n || y < b.n) {
        int r = x >= a.n ? 1 : y >= b.n ? -1 : cle_join(a.v[x], c1, b.v[y], c2, sep);
        if (r < 0) { if (seuls & 1) sort_join(&j, a.v[x], NULL); x++; }
        else if (r > 0) { if (seuls & 2) sort_join(&j, NULL, b.v[y]); y++; }
        else {
            int fin = y;
            while (fin < b.n && !cle_join(a.v[x], c1, b.v[fin], c2, sep)) fin++;
            do { for (int k = y; appaires && k < fin; k++) sort_join(&j, a.v[x], b.v[k]); x++; }
            while (x < a.n && !cle_join(a.v[x], c1, b.v[y], c2, sep));
            y = fin;
        }
    }
    return erreur;
}
