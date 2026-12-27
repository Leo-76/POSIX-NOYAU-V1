static int fait_arret(int ac, char **av)
{
    syscall(SYS_arret, 0, 0, 0); echec("arret");
    return erreur;
}
