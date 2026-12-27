static int fait_unlink(int ac, char **av)
{
    if (ac != 2) return usage("unlink fichier");
    if (unlink(av[1])) echec(av[1]);
    return erreur;
}
