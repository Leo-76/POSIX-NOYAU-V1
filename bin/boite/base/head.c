static int fait_head(int ac, char **av)
{
    int max = 10, i = 1; if (ac > 2 && !strcmp(av[1], "-n")) max = atoi(av[2]), i = 3;
    else if (ac > 1 && av[1][0] == '-' && av[1][1]) max = atoi(av[1] + (av[1][1] == 'n' ? 2 : 1)), i = 2;
    int f = i < ac ? open(av[i], O_RDONLY) : 0; char x;
    if (f < 0) { echec(av[i]); return 1; }
    while (max > 0 && read(f, &x, 1) == 1) { write(1, &x, 1); if (x == '\n') max--; }

    return erreur;
}
