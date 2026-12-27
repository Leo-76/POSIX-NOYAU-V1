static int fait_link(int ac, char **av)
{
    if (ac != 3) return usage("link fichier nom");
    if (link(av[1], av[2])) echec("link");
    return erreur;
}
