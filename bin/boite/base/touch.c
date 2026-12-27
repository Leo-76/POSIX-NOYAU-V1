static int fait_touch(int ac, char **av)
{
    for (int i = 1; i < ac; i++) { if (utime(av[i], 0)) { int f = open(av[i], O_WRONLY | O_CREAT, 0666); if (f < 0) echec(av[i]); else close(f); } }
    return erreur;
}
