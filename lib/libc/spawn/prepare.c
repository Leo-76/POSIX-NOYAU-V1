/* dans le fils : attributs puis actions, dans l'ordre ; rend 0 ou un numero d'erreur */
static int prepare(const posix_spawn_file_actions_t *a, const posix_spawnattr_t *at, int *tube)
{
    if (at) {
        short d = at->drapeaux;
        if (d & POSIX_SPAWN_SETSCHEDULER) { if (sched_setscheduler(0, at->politique, &at->param) < 0) return errno; }
        else if (d & POSIX_SPAWN_SETSCHEDPARAM) { if (sched_setparam(0, &at->param)) return errno; }
        if ((d & POSIX_SPAWN_SETPGROUP) && setpgid(0, at->pgroupe)) return errno;
        if ((d & POSIX_SPAWN_RESETIDS) && (setegid(getgid()) || seteuid(getuid()))) return errno;
        if (d & POSIX_SPAWN_SETSIGDEF) for (int s = 1; s < NSIG; s++) if (sigismember(&at->defauts, s) == 1) signal(s, SIG_DFL);
    }
    for (int i = 0; a && i < a->n; i++) {
        const struct __action *x = &a->v[i];
        if (x->fd == *tube) {                   /* l'action vise le descripteur du tube : on le deplace */
            int n = fcntl(*tube, F_DUPFD, 0);
            if (n < 0) return errno;
            fcntl(n, F_SETFD, FD_CLOEXEC); close(*tube); *tube = n;
        }
        if (x->quoi == A_VA) { if (chdir(x->chemin)) return errno; }
        else if (x->quoi == A_FVA) { if (fchdir(x->fd)) return errno; }
        else if (x->quoi == A_FERME) close(x->fd);   /* deja ferme : ce n'est pas une erreur */
        else if (x->quoi == A_DOUBLE) {
            if (x->de == *tube) return EBADF;
            if (x->de == x->fd) { if (fcntl(x->fd, F_SETFD, 0) < 0) return errno; }
            else if (dup2(x->de, x->fd) < 0) return errno;
        } else {
            close(x->fd);
            int f = open(x->chemin, x->drapeaux, x->mode);
            if (f < 0) return errno;
            if (f != x->fd) { if (dup2(f, x->fd) < 0) return errno; close(f); }
        }
    }
    return 0;
}
