static int fait_pwd(int ac, char **av)
{
    char d[PATH_MAX]; if (getcwd(d, sizeof d)) puts(d); else echec("pwd");
    return erreur;
}
