static int fait_nohup(int ac, char **av)
{
    if (ac < 2) { dprintf(2, "usage: nohup commande [argument...]\n"); return 127; }
    signal(SIGHUP, SIG_IGN);
    if (isatty(1)) {
        int f = open("nohup.out", O_WRONLY | O_CREAT | O_APPEND, 0600);
        if (f < 0) { const char *h = getenv("HOME"); if (h) { char p[PATH_MAX]; snprintf(p, sizeof p, "%s/nohup.out", h); f = open(p, O_WRONLY | O_CREAT | O_APPEND, 0600); } }
        if (f < 0) { echec("nohup.out"); return 127; }
        dprintf(2, "nohup: sortie ajoutee a nohup.out\n");
        dup2(f, 1); close(f);
    }
    if (isatty(2)) dup2(1, 2);
    execvp(av[1], av + 1);
    int e = errno; echec(av[1]);
    return e == ENOENT ? 127 : 126;
}
