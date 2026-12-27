static int fait_chmod(int ac, char **av)
{
    for (int i = 2; i < ac; i++) if (chmod(av[i], strtol(av[1], 0, 8))) echec(av[i]);
    return erreur;
}
