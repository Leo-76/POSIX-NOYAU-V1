/* la partie comparee : apres les champs puis les caracteres a ignorer */
static const char *apres(const char *l, long champs, long octets)
{
    while (champs-- > 0) { while (*l == ' ' || *l == '\t') l++; while (*l && *l != ' ' && *l != '\t') l++; }
    while (octets-- > 0 && *l) l++;
    return l;
}
static int fait_uniq(int ac, char **av)
{
    int c = 0, d = 0, u = 0, i = 1; long champs = 0, octets = 0;
    static const char *usg = "uniq [-c|-d|-u] [-f champs] [-s caracteres] [entree [sortie]]";
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *p = av[i] + 1; *p; p++) {
            if (*p == 'c') c = 1; else if (*p == 'd') d = 1; else if (*p == 'u') u = 1;
            else if (*p == 'f' || *p == 's') {
                char o = *p, *v = valeur(p, &i, ac, av), *fin;
                if (!v) return usage(usg);
                long n = strtol(v, &fin, 10);
                if (*fin || n < 0) return usage(usg);
                if (o == 'f') champs = n; else octets = n;
                break;
            } else return usage(usg);
        }
    }
    FILE *f = ouvre(i < ac ? av[i] : NULL), *s = i + 1 < ac ? fopen(av[i + 1], "w") : stdout;
    if (!f || !s) return 1;
    char *l = NULL, *avant = NULL; size_t cap = 0; int nb = 0;
    for (;;) {
        int encore = ligne_de(f, &l, &cap);
        if (encore && avant && !strcmp(apres(l, champs, octets), apres(avant, champs, octets))) { nb++; continue; }
        if (avant && !(d && nb < 2) && !(u && nb > 1)) { if (c) fprintf(s, "%7d ", nb); fputs(avant, s); fputc('\n', s); }
        if (!encore) break;
        free(avant); avant = strdup(l); nb = 1;
    }
    fflush(s);
    return 0;
}
