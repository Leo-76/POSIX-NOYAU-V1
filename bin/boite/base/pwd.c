static int fait_pwd(int ac, char **av)
{
    int physique = 0;
    for (int i = 1; i < ac; i++) {
        if (!strcmp(av[i], "-L")) physique = 0;
        else if (!strcmp(av[i], "-P")) physique = 1;
        else return usage("pwd [-L|-P]");
    }
    char d[PATH_MAX], *v = getenv("PWD");
    struct stat a, b;
    /* -L : $PWD s'il designe bien le repertoire courant et ne contient ni . ni .. */
    if (!physique && v && *v == '/' && !strstr(v, "/./") && !strstr(v, "/../") && !stat(v, &a) && !stat(".", &b)
        && a.st_ino == b.st_ino && a.st_dev == b.st_dev) {
        size_t l = strlen(v);
        if (!(l > 2 && (!strcmp(v + l - 2, "/.") || !strcmp(v + l - 3, "/..")))) { puts(v); return erreur; }
    }
    if (getcwd(d, sizeof d)) puts(d); else echec("pwd");
    return erreur;
}
