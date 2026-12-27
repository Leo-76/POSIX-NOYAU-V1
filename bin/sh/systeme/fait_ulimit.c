/* ulimit, hash et fc, internes au shell */

/* ---------- ulimit [-HSf] [blocs|unlimited] : taille de fichier en blocs de 512 octets ---------- */
static int fait_ulimit(int ac, char **av)
{
    int i = 1, dure = 0, douce = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'H') dure = 1; else if (*o == 'S') douce = 1;
            else if (*o != 'f') { dprintf(2, "ulimit: seule la limite de taille de fichier (-f) existe\n"); return 2; }
        }
    }
    struct rlimit l;
    if (getrlimit(RLIMIT_FSIZE, &l)) { perror("ulimit"); return 1; }
    if (i >= ac) {
        rlim_t v = dure && !douce ? l.rlim_max : l.rlim_cur;
        if (v == RLIM_INFINITY) puts("unlimited"); else printf("%lu\n", v / 512);
        return 0;
    }
    rlim_t v = RLIM_INFINITY;
    if (strcmp(av[i], "unlimited")) {
        char *f; long n = strtol(av[i], &f, 10);
        if (!*av[i] || *f || n < 0) { dprintf(2, "ulimit: nombre incorrect : %s\n", av[i]); return 2; }
        v = (rlim_t)n * 512;
    }
    if (!dure && !douce) dure = douce = 1;
    if (douce) l.rlim_cur = v;
    if (dure) l.rlim_max = v;
    if (l.rlim_cur > l.rlim_max && !douce) l.rlim_cur = l.rlim_max;
    if (setrlimit(RLIMIT_FSIZE, &l)) { perror("ulimit"); return 1; }
    return 0;
}
