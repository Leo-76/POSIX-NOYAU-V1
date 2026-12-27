/* ---------- kill ---------- */
static const struct { const char *n; int s; } signaux[] = {
    { "HUP", SIGHUP }, { "INT", SIGINT }, { "QUIT", SIGQUIT }, { "ILL", SIGILL }, { "TRAP", SIGTRAP }, { "ABRT", SIGABRT }, { "BUS", SIGBUS },
    { "FPE", SIGFPE }, { "KILL", SIGKILL }, { "USR1", SIGUSR1 }, { "SEGV", SIGSEGV }, { "USR2", SIGUSR2 }, { "PIPE", SIGPIPE },
    { "ALRM", SIGALRM }, { "TERM", SIGTERM }, { "CHLD", SIGCHLD }, { "CONT", SIGCONT }, { "STOP", SIGSTOP }, { "TSTP", SIGTSTP },
    { "TTIN", SIGTTIN }, { "TTOU", SIGTTOU }, { "URG", SIGURG }, { "XCPU", SIGXCPU }, { "XFSZ", SIGXFSZ }, { "VTALRM", SIGVTALRM },
    { "PROF", SIGPROF }, { "SYS", SIGSYS } };
#define NB_SIGNAUX (int)(sizeof signaux / sizeof *signaux)
static int numero_signal(const char *n)
{
    if (isdigit(*n)) { char *f; long v = strtol(n, &f, 10); return !*f && v < NSIG ? (int)v : -1; }
    for (int k = 0; k < NB_SIGNAUX; k++) if (!strcmp(n, signaux[k].n)) return signaux[k].s;
    return -1;
}
static int fait_kill(int ac, char **av)
{
    static const char *u = "kill [-s signal | -signal] pid... | kill -l [numero]";
    int s = SIGTERM, i = 1;
    if (i < ac && !strcmp(av[i], "-l")) {
        if (i + 1 >= ac) { for (int k = 0; k < NB_SIGNAUX; k++) printf("%s%s", k ? " " : "", signaux[k].n); printf("\n"); return 0; }
        int v = atoi(av[i + 1]); if (v > 128) v -= 128;
        for (int k = 0; k < NB_SIGNAUX; k++) if (signaux[k].s == v) { puts(signaux[k].n); return 0; }
        dprintf(2, "kill: signal inconnu : %s\n", av[i + 1]); return 1;
    }
    if (i < ac && av[i][0] == '-' && av[i][1] && strcmp(av[i], "--")) {
        const char *n = av[i] + 1;
        if (!strcmp(n, "s")) { if (++i >= ac) return usage(u); n = av[i]; }
        if ((s = numero_signal(n)) < 0) { dprintf(2, "kill: signal inconnu : %s\n", n); return 2; }
        i++;
    }
    if (i < ac && !strcmp(av[i], "--")) i++;
    if (i >= ac) return usage(u);
    for (; i < ac; i++) {
        char *f; long p = strtol(av[i], &f, 10);
        if (!*av[i] || *f) { dprintf(2, "kill: identifiant incorrect : %s\n", av[i]); erreur = 1; }
        else if (kill(p, s)) echec(av[i]);
    }
    return erreur;
}
