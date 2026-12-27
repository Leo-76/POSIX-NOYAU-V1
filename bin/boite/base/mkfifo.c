static int fait_mkfifo(int ac, char **av)
{
    for (int i = 1; i < ac; i++) if (mkfifo(av[i], 0666)) echec(av[i]);
    return erreur;
}
