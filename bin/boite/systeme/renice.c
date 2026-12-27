static int fait_renice(int ac, char **av)
{
    static const char *u = "renice [-g|-p|-u] -n increment identifiant...";
    int i = 1, genre = PRIO_PROCESS, vu = 0; long n = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (!strcmp(av[i], "-g")) genre = PRIO_PGRP;
        else if (!strcmp(av[i], "-p")) genre = PRIO_PROCESS;
        else if (!strcmp(av[i], "-u")) genre = PRIO_USER;
        else if (av[i][1] == 'n') {
            char *v = valeur(av[i] + 1, &i, ac, av);
            if (!v || !nombre_entier(v, &n)) return usage(u);
            vu = 1;
        } else return usage(u);
    }
    if (!vu || i >= ac) return usage(u);
    for (; i < ac; i++) {
        long id;
        struct passwd *p = genre == PRIO_USER ? getpwnam(av[i]) : NULL;
        if (p) id = p->pw_uid;
        else if (!nombre_entier(av[i], &id)) { dprintf(2, "renice: identifiant incorrect : %s\n", av[i]); erreur = 1; continue; }
        errno = 0;
        int v = getpriority(genre, id);
        if (errno || setpriority(genre, id, v + (int)n)) echec(av[i]);
    }
    return erreur;
}
