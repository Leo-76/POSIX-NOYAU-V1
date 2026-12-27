/* ---------- expand, unexpand ---------- */
struct taquets { long v[64]; int n; };
static int lit_taquets(struct taquets *t, const char *s)
{
    t->n = 0;
    while (*s) {
        char *f; long x = strtol(s, &f, 10);
        if (f == s || x < 1 || t->n == 64 || (t->n && x <= t->v[t->n - 1])) return 0;
        t->v[t->n++] = x;
        for (s = f; *s == ',' || *s == ' ';) s++;
    }
    return t->n > 0;
}
/* colonne du taquet suivant c, ou -1 s'il n'y en a plus */
static long taquet(const struct taquets *t, long c)
{
    if (t->n == 1) return (c / t->v[0] + 1) * t->v[0];
    for (int k = 0; k < t->n; k++) if (t->v[k] > c) return t->v[k];
    return -1;
}
static int fait_expand(int ac, char **av, int inverse)
{
    struct taquets t = { { 8 }, 1 }; int i = 1, tout = 0, liste = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (inverse && !strcmp(av[i], "-a")) { tout = 1; continue; }
        const char *v = av[i][1] == 't' ? valeur(av[i] + 1, &i, ac, av) : av[i] + 1;
        if (!v || !lit_taquets(&t, v)) return usage(inverse ? "unexpand [-a] [-t taquets] [fichier...]" : "expand [-t taquets] [fichier...]");
        liste = 1;
    }
    if (liste) tout = 1;
    do {
        FILE *f = ouvre(i < ac ? av[i] : NULL);
        if (!f) continue;
        long col = 0, blancs = 0, depart = 0; int c, tete = 1;
        while ((c = fgetc(f)) != EOF) {
            if (!inverse) {
                if (c == '\t') { long s = taquet(&t, col); if (s < 0) s = col + 1; for (; col < s; col++) putchar(' '); continue; }
            } else if ((c == ' ' || c == '\t') && (tete || tout)) {
                if (!blancs) depart = col;
                long s = taquet(&t, col);
                col = c == ' ' || s < 0 ? col + 1 : s;
                blancs++;
                continue;
            }
            if (blancs) {                   /* rend les blancs avec le plus de tabulations possible */
                long x = depart, s;
                while (blancs > 1 || c == '\n' || tete ? (s = taquet(&t, x)) >= 0 && s <= col : 0) putchar('\t'), x = s;
                for (; x < col; x++) putchar(' ');
                blancs = 0;
            }
            putchar(c);
            if (c == '\n') col = 0, tete = 1;
            else if (c == '\b') col = col ? col - 1 : 0;
            else col++, tete = 0;
        }
        for (long x = depart; blancs && x < col; x++) putchar(' ');
        ferme(f);
    } while (++i < ac);
    return erreur;
}
