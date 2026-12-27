/* ---------- time ---------- */
static int fait_time(int ac, char **av)
{
    int i = 1;
    if (i < ac && !strcmp(av[i], "-p")) i++;
    if (i < ac && !strcmp(av[i], "--")) i++;
    if (i >= ac) return usage("time [-p] commande [argument...]");
    struct tms t; clock_t debut = times(&t);
    pid_t p = fork();
    if (p < 0) { echec("fork"); return 126; }
    if (!p) { execvp(av[i], av + i); int e = errno; echec(av[i]); _exit(e == ENOENT ? 127 : 126); }
    int e; while (waitpid(p, &e, 0) < 0 && errno == EINTR) {}
    clock_t fin = times(&t), v[3] = { fin - debut, t.tms_cutime, t.tms_cstime };
    static const char *noms[] = { "real", "user", "sys" };
    for (int k = 0; k < 3; k++) dprintf(2, "%s %ld.%02ld\n", noms[k], v[k] / CLK_TCK, v[k] % CLK_TCK * 100 / CLK_TCK);
    return WIFSIGNALED(e) ? 128 + WTERMSIG(e) : WEXITSTATUS(e);
}
