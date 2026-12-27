/* posix_spawn : fork puis execve ; un tube ferme par execve rapporte au pere l'erreur du fils */
#include <libc.h>
#include <spawn.h>

#define OUVERTS 32                              /* descripteurs par processus dans ce noyau */
enum { A_OUVRE, A_FERME, A_DOUBLE, A_VA, A_FVA };
struct __action { int quoi, fd, de, drapeaux; mode_t mode; char *chemin; };

int posix_spawn_file_actions_init(posix_spawn_file_actions_t *a) { a->v = NULL; a->n = a->cap = 0; return 0; }
int posix_spawn_file_actions_destroy(posix_spawn_file_actions_t *a)
{
    for (int i = 0; i < a->n; i++) free(a->v[i].chemin);
    free(a->v);
    return posix_spawn_file_actions_init(a);
}
static int ajoute(posix_spawn_file_actions_t *a, struct __action x)
{
    if (a->n == a->cap) {
        int cap = a->cap * 2 + 4;
        struct __action *v = realloc(a->v, cap * sizeof *v);
        if (!v) { free(x.chemin); return ENOMEM; }
        a->v = v; a->cap = cap;
    }
    a->v[a->n++] = x;
    return 0;
}
static int correct(int fd) { return fd >= 0 && fd < OUVERTS; }
int posix_spawn_file_actions_addopen(posix_spawn_file_actions_t *a, int fd, const char *chemin, int drapeaux, mode_t mode)
{
    if (!correct(fd)) return EBADF;
    char *c = strdup(chemin);
    if (!c) return ENOMEM;
    return ajoute(a, (struct __action){ A_OUVRE, fd, -1, drapeaux, mode, c });
}
int posix_spawn_file_actions_addchdir(posix_spawn_file_actions_t *a, const char *chemin)
{
    char *c = strdup(chemin);
    return c ? ajoute(a, (struct __action){ A_VA, -1, -1, 0, 0, c }) : ENOMEM;
}
int posix_spawn_file_actions_addfchdir(posix_spawn_file_actions_t *a, int fd)
{
    return correct(fd) ? ajoute(a, (struct __action){ A_FVA, fd, -1, 0, 0, NULL }) : EBADF;
}
int posix_spawn_file_actions_addclose(posix_spawn_file_actions_t *a, int fd)
{
    return correct(fd) ? ajoute(a, (struct __action){ A_FERME, fd, -1, 0, 0, NULL }) : EBADF;
}
int posix_spawn_file_actions_adddup2(posix_spawn_file_actions_t *a, int de, int vers)
{
    return correct(de) && correct(vers) ? ajoute(a, (struct __action){ A_DOUBLE, vers, de, 0, 0, NULL }) : EBADF;
}

int posix_spawnattr_init(posix_spawnattr_t *a) { memset(a, 0, sizeof *a); return 0; }
int posix_spawnattr_destroy(posix_spawnattr_t *a) { (void)a; return 0; }
int posix_spawnattr_getflags(const posix_spawnattr_t *a, short *d) { *d = a->drapeaux; return 0; }
int posix_spawnattr_setflags(posix_spawnattr_t *a, short d) { if (d & ~0x3f) return EINVAL; a->drapeaux = d; return 0; }
int posix_spawnattr_getpgroup(const posix_spawnattr_t *a, pid_t *p) { *p = a->pgroupe; return 0; }
int posix_spawnattr_setpgroup(posix_spawnattr_t *a, pid_t p) { a->pgroupe = p; return 0; }
int posix_spawnattr_getschedparam(const posix_spawnattr_t *a, struct sched_param *p) { *p = a->param; return 0; }
int posix_spawnattr_setschedparam(posix_spawnattr_t *a, const struct sched_param *p) { a->param = *p; return 0; }
int posix_spawnattr_getschedpolicy(const posix_spawnattr_t *a, int *p) { *p = a->politique; return 0; }
int posix_spawnattr_setschedpolicy(posix_spawnattr_t *a, int p)
{
    if (p != SCHED_OTHER && p != SCHED_FIFO && p != SCHED_RR) return EINVAL;
    a->politique = p;
    return 0;
}
int posix_spawnattr_getsigdefault(const posix_spawnattr_t *a, sigset_t *s) { *s = a->defauts; return 0; }
int posix_spawnattr_setsigdefault(posix_spawnattr_t *a, const sigset_t *s) { a->defauts = *s; return 0; }
int posix_spawnattr_getsigmask(const posix_spawnattr_t *a, sigset_t *s) { *s = a->masque; return 0; }
int posix_spawnattr_setsigmask(posix_spawnattr_t *a, const sigset_t *s) { a->masque = *s; return 0; }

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
int posix_spawn(pid_t *pid, const char *chemin, const posix_spawn_file_actions_t *a, const posix_spawnattr_t *at, char *const argv[], char *const envp[])
{
    return lance(pid, chemin, a, at, argv, envp, 0);
}
/* la recherche suit le PATH du processus appelant */
int posix_spawnp(pid_t *pid, const char *fichier, const posix_spawn_file_actions_t *a, const posix_spawnattr_t *at, char *const argv[], char *const envp[])
{
    if (strchr(fichier, '/')) return lance(pid, fichier, a, at, argv, envp, 0);
    const char *p = getenv("PATH"); if (!p) p = "/bin";
    while (*p) {
        char t[PATH_MAX]; int n = 0;
        while (*p && *p != ':') { if (n < PATH_MAX - 2) t[n++] = *p; p++; }
        if (*p) p++;
        if (!n) t[n++] = '.';
        snprintf(t + n, sizeof t - n, "/%s", fichier);
        if (!access(t, X_OK)) return lance(pid, t, a, at, argv, envp, 0);
    }
    return ENOENT;
}
