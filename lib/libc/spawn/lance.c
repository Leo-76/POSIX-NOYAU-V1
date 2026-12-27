static int lance(pid_t *pid, const char *chemin, const posix_spawn_file_actions_t *a, const posix_spawnattr_t *at,
                 char *const argv[], char *const envp[], int cherche)
{
    int t[2];
    if (pipe(t)) return errno;
    int haut = fcntl(t[1], F_DUPFD, 16);        /* loin des descripteurs usuels */
    if (haut >= 0) { close(t[1]); t[1] = haut; }
    fcntl(t[0], F_SETFD, FD_CLOEXEC); fcntl(t[1], F_SETFD, FD_CLOEXEC);
    /* aucun signal pendant la preparation : les fonctions du pere ne doivent pas tourner dans le fils */
    sigset_t tout = ~0UL, avant;
    sigprocmask(SIG_SETMASK, &tout, &avant);
    pid_t p = fork();
    if (p == 0) {
        close(t[0]);
        int e = prepare(a, at, &t[1]);
        if (!e) {
            for (int s = 1; s < NSIG; s++) {
                struct sigaction sa;
                if (!sigaction(s, NULL, &sa) && sa.sa_handler != SIG_IGN && sa.sa_handler != SIG_DFL) signal(s, SIG_DFL);
            }
            sigprocmask(SIG_SETMASK, at && (at->drapeaux & POSIX_SPAWN_SETSIGMASK) ? &at->masque : &avant, NULL);
            if (cherche) { environ = (char **)envp; execvp(chemin, argv); }
            else execve(chemin, argv, envp);
            e = errno;
        }
        write(t[1], &e, sizeof e);
        _exit(127);
    }
    int e = p < 0 ? errno : 0;
    close(t[1]);
    if (p > 0) {
        ssize_t r;
        while ((r = read(t[0], &e, sizeof e)) < 0 && errno == EINTR) { }
        if (r != sizeof e) e = 0;
        else while (waitpid(p, NULL, 0) < 0 && errno == EINTR) { }
    }
    close(t[0]);
    sigprocmask(SIG_SETMASK, &avant, NULL);
    if (!e && pid) *pid = p;
    return e;
}
