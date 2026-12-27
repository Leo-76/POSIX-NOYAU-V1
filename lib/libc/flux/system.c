int system(const char *c)
{
    if (!c) return !access("/bin/sh", X_OK);
    struct sigaction ign = { SIG_IGN, 0, 0, 0 }, ai, aq;
    sigset_t chld, ancien; sigemptyset(&chld); sigaddset(&chld, SIGCHLD);
    sigaction(SIGINT, &ign, &ai); sigaction(SIGQUIT, &ign, &aq); sigprocmask(SIG_BLOCK, &chld, &ancien);
    pid_t p = fork();
    int st = -1;
    if (!p) {
        sigaction(SIGINT, &ai, 0); sigaction(SIGQUIT, &aq, 0); sigprocmask(SIG_SETMASK, &ancien, 0);
        execlp("sh", "sh", "-c", c, (char *)0); _exit(127);
    }
    if (p > 0) while (waitpid(p, &st, 0) < 0) if (errno != EINTR) { st = -1; break; }
    sigaction(SIGINT, &ai, 0); sigaction(SIGQUIT, &aq, 0); sigprocmask(SIG_SETMASK, &ancien, 0);
    return st;
}
