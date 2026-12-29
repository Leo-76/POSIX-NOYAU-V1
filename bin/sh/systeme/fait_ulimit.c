/* ulimit [-H|-S] -a ; ulimit [-H|-S] [-c|-d|-f|-n|-s|-t|-v] [valeur|unlimited] */
static const struct { char o; int res; unsigned long unite; const char *nom; } limites[] = {
    { 'c', RLIMIT_CORE, 512, "fichiers core (blocs de 512 octets)" }, { 'd', RLIMIT_DATA, 1024, "donnees (Kio)" },
    { 'f', RLIMIT_FSIZE, 512, "taille de fichier (blocs de 512 octets)" }, { 'n', RLIMIT_NOFILE, 1, "fichiers ouverts" },
    { 's', RLIMIT_STACK, 1024, "pile (Kio)" }, { 't', RLIMIT_CPU, 1, "temps processeur (s)" }, { 'v', RLIMIT_AS, 1024, "memoire virtuelle (Kio)" } };
#define NLIMITES ((int)(sizeof limites / sizeof *limites))
static void ecrit_limite(int k, int dure)
{
    struct rlimit l;
    if (getrlimit(limites[k].res, &l)) { perror("ulimit"); return; }
    rlim_t v = dure ? l.rlim_max : l.rlim_cur;
    if (v == RLIM_INFINITY) puts("unlimited"); else printf("%lu\n", v / limites[k].unite);
}
static int fait_ulimit(int ac, char **av)
{
    int i = 1, dure = 0, douce = 0, tout = 0, k = 2;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'H') dure = 1; else if (*o == 'S') douce = 1; else if (*o == 'a') tout = 1;
            else {
                int j = 0;
                while (j < NLIMITES && limites[j].o != *o) j++;
                if (j == NLIMITES) { dprintf(2, "usage: ulimit [-H|-S] [-a|-c|-d|-f|-n|-s|-t|-v] [valeur]\n"); return 2; }
                k = j;
            }
        }
    }
    if (tout) {
        for (int j = 0; j < NLIMITES; j++) { printf("-%c %-40s ", limites[j].o, limites[j].nom); ecrit_limite(j, dure && !douce); }
        return 0;
    }
    if (i >= ac) { ecrit_limite(k, dure && !douce); return 0; }
    struct rlimit l;
    if (getrlimit(limites[k].res, &l)) { perror("ulimit"); return 1; }
    rlim_t v = RLIM_INFINITY;
    if (strcmp(av[i], "unlimited")) {
        char *f; long n = strtol(av[i], &f, 10);
        if (!*av[i] || *f || n < 0) { dprintf(2, "ulimit: nombre incorrect : %s\n", av[i]); return 2; }
        v = (rlim_t)n * limites[k].unite;
    }
    if (!dure && !douce) dure = douce = 1;
    if (douce) l.rlim_cur = v;
    if (dure) l.rlim_max = v;
    if (l.rlim_cur > l.rlim_max && !douce) l.rlim_cur = l.rlim_max;
    if (setrlimit(limites[k].res, &l)) { perror("ulimit"); return 1; }
    return 0;
}
