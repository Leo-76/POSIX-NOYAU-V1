/* ---------- readlink et realpath ---------- */
static int fait_readlink(int ac, char **av)
{
    int i = 1, nu = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (strcmp(av[i], "-n")) return usage("readlink [-n] lien");
        nu = 1;
    }
    if (ac - i != 1) return usage("readlink [-n] lien");
    char t[PATH_MAX];
    ssize_t n = readlink(av[i], t, sizeof t - 1);
    if (n < 0) { echec(av[i]); return 1; }
    t[n] = 0;
    printf(nu ? "%s" : "%s\n", t);
    return 0;
}
