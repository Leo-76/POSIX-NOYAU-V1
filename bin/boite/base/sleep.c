static int fait_sleep(int ac, char **av)
{
    sleep(atoi(av[1]));
    return erreur;
}
