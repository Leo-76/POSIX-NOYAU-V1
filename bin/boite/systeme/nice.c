/* ---------- nice, renice ---------- */
static int nombre_entier(const char *s, long *v) { char *f; *v = strtol(s, &f, 10); return *s && !*f; }
static int fait_nice(int ac, char **av)
{
    static const char *u = "nice [-n increment] commande [argument...]";
    int i = 1; long n = 10;
    if (i < ac && !strncmp(av[i], "-n", 2)) {
        char *v = valeur(av[i] + 1, &i, ac, av); i++;
        if (!v || !nombre_entier(v, &n)) return usage(u);
    }
    if (i < ac && !strcmp(av[i], "--")) i++;
    if (i >= ac) {                      /* sans commande : la valeur courante */
        if (ac > 1) return usage(u);
        printf("%d\n", getpriority(PRIO_PROCESS, 0));
        return 0;
    }
    errno = 0;
    if (nice((int)n) == -1 && errno) perror("nice");       /* la commande est lancee quand meme */
    execvp(av[i], av + i);
    int e = errno; echec(av[i]);
    return e == ENOENT ? 127 : 126;
}
