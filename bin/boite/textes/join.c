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
static void sort_join(const char *a, int ca, const char *b, int cb, int sep)
{
    char s = sep ? sep : ' '; int n = 0;
    const char *c = champ(a ? a : b, sep, a ? ca : cb, &n);
    if (c) fwrite(c, 1, n, stdout);
    for (int cote = 0; cote < 2; cote++) {
        const char *l = cote ? b : a; int saute = cote ? cb : ca;
        if (!l) continue;
        for (int k = 1; (c = champ(l, sep, k, &n)); k++) {
            if (!sep && !n && !c[0]) break;
            if (k != saute) { putchar(s); fwrite(c, 1, n, stdout); }
        }
    }
    putchar('\n');
}
static int fait_join(int ac, char **av)
{
    int c1 = 1, c2 = 1, sep = 0, seuls = 0, i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        char o = av[i][1]; const char *v = av[i][2] ? av[i] + 2 : ++i < ac ? av[i] : "";
        if (o == '1') c1 = atoi(v); else if (o == '2') c2 = atoi(v); else if (o == 't') sep = *v;
        else if (o == 'a' && (*v == '1' || *v == '2')) seuls |= 1 << (*v - '1');
        else { dprintf(2, "join: -%c non pris en charge\n", o); return 2; }
    }
    if (ac - i != 2 || c1 < 1 || c2 < 1) { dprintf(2, "usage: join [-1 n] [-2 n] [-t c] [-a n] f1 f2\n"); return 2; }
    struct lignes a = { 0 }, b = { 0 };
    lit_tout(&a, i + 1, av, i); lit_tout(&b, ac, av, i + 1);
    int x = 0, y = 0;
    while (x < a.n || y < b.n) {
        int r = x >= a.n ? 1 : y >= b.n ? -1 : cle_join(a.v[x], c1, b.v[y], c2, sep);
        if (r < 0) { if (seuls & 1) sort_join(a.v[x], c1, NULL, c2, sep); x++; }
        else if (r > 0) { if (seuls & 2) sort_join(NULL, c1, b.v[y], c2, sep); y++; }
        else {
            int fin = y;
            while (fin < b.n && !cle_join(a.v[x], c1, b.v[fin], c2, sep)) fin++;
            do { for (int k = y; k < fin; k++) sort_join(a.v[x], c1, b.v[k], c2, sep); x++; }
            while (x < a.n && !cle_join(a.v[x], c1, b.v[y], c2, sep));
            y = fin;
        }
    }
    return erreur;
}
