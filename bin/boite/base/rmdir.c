static int fait_rmdir(int ac, char **av)
{
    for (int i = 1; i < ac; i++) if (rmdir(av[i])) echec(av[i]);
    return erreur;
}
