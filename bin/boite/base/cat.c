static int fait_cat(int ac, char **av)
{
    if (ac == 1) copie_flux(0, 1);
    for (int i = 1; i < ac; i++) { int f = open(av[i], O_RDONLY); if (f < 0) { echec(av[i]); continue; } copie_flux(f, 1); close(f); }

    return erreur;
}
