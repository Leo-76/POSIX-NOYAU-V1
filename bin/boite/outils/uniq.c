static int fait_uniq(int ac, char **av)
{
    int c = 0, d = 0, u = 0, i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) for (char *p = av[i] + 1; *p; p++) c |= *p == 'c', d |= *p == 'd', u |= *p == 'u';
    FILE *f = ouvre(i < ac ? av[i] : NULL), *s = i + 1 < ac ? fopen(av[i + 1], "w") : stdout;
    if (!f || !s) return 1;
    char *l = NULL, *avant = NULL; size_t cap = 0; int nb = 0;
    for (;;) {
        int encore = ligne_de(f, &l, &cap);
        if (encore && avant && !strcmp(l, avant)) { nb++; continue; }
        if (avant && !(d && nb < 2) && !(u && nb > 1)) { if (c) fprintf(s, "%7d ", nb); fputs(avant, s); fputc('\n', s); }
        if (!encore) break;
        free(avant); avant = strdup(l); nb = 1;
    }
    fflush(s);
    return 0;
}
