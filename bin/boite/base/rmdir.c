static int fait_rmdir(int ac, char **av)
{
    static const char *u = "rmdir [-p] repertoire...";
    int i = 1, p = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (strcmp(av[i], "-p")) return usage(u);
        p = 1;
    }
    if (i >= ac) return usage(u);
    for (; i < ac; i++) {
        if (rmdir(av[i])) { echec(av[i]); continue; }
        for (char *c; p && (c = strrchr(av[i], '/')); ) {       /* puis les parents nommes */
            while (c > av[i] && c[-1] == '/') c--;
            if (c == av[i]) break;
            *c = 0;
            if (rmdir(av[i])) { echec(av[i]); break; }
        }
    }
    return erreur;
}
