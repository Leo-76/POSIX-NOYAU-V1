static int fait_env(int ac, char **av)
{
    int i = 1;
    for (; i < ac && av[i][0] == '-'; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (strcmp(av[i], "-i") && strcmp(av[i], "-")) return usage("env [-i] [nom=valeur]... [commande [argument...]]");
        static char *vide[] = { NULL };
        environ = vide;
    }
    for (; i < ac && strchr(av[i], '='); i++) if (putenv(av[i])) { echec("env"); return 125; }
    if (i == ac) {
        for (int k = 0; environ[k]; k++) puts(environ[k]);
        return erreur;
    }
    fflush(stdout);
    execvp(av[i], av + i);
    int e = errno;
    perror(av[i]);
    return e == ENOENT ? 127 : 126;
}
