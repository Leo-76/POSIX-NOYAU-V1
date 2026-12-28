static int fait_mkfifo(int ac, char **av)
{
    static const char *u = "mkfifo [-m mode] fichier...";
    int i = 1; const char *mode = NULL;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (av[i][1] != 'm' || !(mode = valeur(av[i] + 1, &i, ac, av))) return usage(u);
    }
    mode_t m = 0;
    if (i >= ac || (mode && lit_mode(mode, 0666, 0, &m))) return usage(u);
    for (; i < ac; i++) if (mkfifo(av[i], 0666) || (mode && chmod(av[i], m))) echec(av[i]);
    return erreur;
}
