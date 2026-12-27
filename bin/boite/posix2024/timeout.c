/* ---------- timeout ---------- */
/* nombre decimal suivi de s, m, h ou d, en millisecondes ; -1 si incorrect */
static long long duree(const char *t)
{
    long long v = 0, m = 1000; int chiffres = 0;
    for (; isdigit(*t); t++, chiffres++) if (v < 100000000000LL) v = v * 10 + *t - '0';
    v *= 1000;
    if (*t == '.') { t++; for (int p = 100; isdigit(*t); t++, p /= 10, chiffres++) v += (*t - '0') * p; }
    if (!chiffres) return -1;
    if (*t == 'm') m = 60000, t++; else if (*t == 'h') m = 3600000, t++; else if (*t == 'd') m = 86400000, t++; else if (*t == 's') t++;
    return *t ? -1 : v / 1000 * m + v % 1000 * m / 1000;
}
static volatile int delai_recu;
static void delai_note(int s) { delai_recu = s; }
static int fait_timeout(int ac, char **av)
{
    static const char *u = "timeout [-fp] [-k duree] [-s signal] duree commande [argument...]";
    int i = 1, devant = 0, garde = 0, sig = SIGTERM; long long apres = 0, d;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'f') devant = 1; else if (*o == 'p') garde = 1;
            else if (*o == 'k' || *o == 's') {
                char l = *o, *v = valeur(o, &i, ac, av);
                if (!v) return usage(u), 125;
                if (l == 'k') { if ((apres = duree(v)) < 0) return usage(u), 125; }
                else {
                    char m[16]; int k = 0;
                    while (v[k] && k < 15) m[k] = toupper((unsigned char)v[k]), k++;
                    m[k] = 0;
                    if (v[k] || (sig = numero_signal(strncmp(m, "SIG", 3) ? m : m + 3)) <= 0) { dprintf(2, "timeout: signal inconnu : %s\n", v); return 125; }
                }
                break;
            } else return usage(u), 125;
        }
    }
    if (ac - i < 2 || (d = duree(av[i])) < 0) return usage(u), 125;
    i++;
    if (!devant) setpgid(0, 0);
    static const int relayes[] = { SIGHUP, SIGINT, SIGQUIT, SIGTERM, SIGALRM, SIGUSR1, SIGUSR2 };
    struct sigaction a, avant[7];
    memset(&a, 0, sizeof a); a.sa_handler = delai_note;
    for (int k = 0; k < 7; k++) {
        sigaction(relayes[k], &a, &avant[k]);
        if (avant[k].sa_handler == SIG_IGN) sigaction(relayes[k], &avant[k], NULL);
    }
    pid_t p = fork();
    if (p < 0) { echec("timeout"); return 125; }
    if (!p) {
        for (int k = 0; k < 7; k++) sigaction(relayes[k], &avant[k], NULL);
        execvp(av[i], av + i);
        int e = errno; echec(av[i]); _exit(e == ENOENT ? 127 : 126);
    }
    signal(SIGTTIN, SIG_IGN); signal(SIGTTOU, SIG_IGN);
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    long long debut = t.tv_sec * 1000LL + t.tv_nsec / 1000000, limite = d ? debut + d : 0;
    int st = 0, expire = 0, envoye = 0;
    for (;;) {
        pid_t r = waitpid(p, &st, WNOHANG);
        if (r == p) break;
        if (r < 0 && errno != EINTR) { echec("timeout"); return 125; }
        clock_gettime(CLOCK_MONOTONIC, &t);
        long long ici = t.tv_sec * 1000LL + t.tv_nsec / 1000000;
        int s = 0;
        if (delai_recu) s = delai_recu, delai_recu = 0;
        else if (limite && ici >= limite) {
            if (!envoye) s = sig, expire = 1, envoye = 1; else s = SIGKILL;
            limite = 0;
        }
        if (s) {
            if (expire && apres && !limite && s != SIGKILL) limite = ici + apres;
            /* au groupe entier, sauf -f ; timeout lui-meme doit survivre pour rendre compte */
            if (devant) kill(p, s);
            else if (s == SIGKILL) kill(0, s);               /* le groupe entier, timeout compris */
            else { struct sigaction ign, ancien; memset(&ign, 0, sizeof ign); ign.sa_handler = SIG_IGN; sigaction(s, &ign, &ancien); kill(0, s); sigaction(s, &ancien, NULL); }
            if (s != SIGKILL && s != SIGCONT) kill(p, SIGCONT);
        }
        struct timespec pause = { 0, 5000000 };
        nanosleep(&pause, NULL);
    }
    if (expire && !garde) return WIFSIGNALED(st) && WTERMSIG(st) == SIGKILL ? 128 + SIGKILL : 124;
    if (WIFSIGNALED(st)) { fflush(stdout); signal(WTERMSIG(st), SIG_DFL); raise(WTERMSIG(st)); return 128 + WTERMSIG(st); }
    return WEXITSTATUS(st);
}
