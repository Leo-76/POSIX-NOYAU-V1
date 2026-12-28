static int fait_cat(int ac, char **av)
{
    if (ac == 1) copie_flux(0, 1);
    int i = 1;
    while (i < ac && !strcmp(av[i], "-u")) i++;          /* -u : la sortie n'est jamais retardee ici */
    if (i < ac && !strcmp(av[i], "--")) i++;
    if (i == ac && ac > 1) copie_flux(0, 1);
    for (; i < ac; i++) {
        int f = strcmp(av[i], "-") ? open(av[i], O_RDONLY) : 0;
        if (f < 0) { echec(av[i]); continue; }
        copie_flux(f, 1); if (f) close(f);
    }

    return erreur;
}
