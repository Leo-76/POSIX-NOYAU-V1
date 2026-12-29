/* essais des appels de sys/bsd, inclus par essai_lib.c (v, total et bons viennent de lui) */
#include <sys/unistd.h>
#include <sys/procctl.h>
#include <debogue.h>

static int fini_bien(pid_t p)
{
    int e = -1;
    return waitpid(p, &e, 0) == p && WIFEXITED(e) && !WEXITSTATUS(e);
}

static void essais_rfork(void)
{
    int t[2], d;
    char c = 0;
    errno = 0;
    v("rfork : RFFDG et RFCFDG", rfork(RFPROC | RFFDG | RFCFDG) == -1 && errno == EINVAL);
    v("rfork : table partagee refusee", rfork(RFPROC) == -1 && errno == EINVAL);
    v("rfork : drapeau inconnu", rfork(1 << 5) == -1 && errno == EINVAL);
    v("pipe", !pipe(t));
    fflush(stdout);
    pid_t p = rfork(RFPROC | RFFDG);
    if (!p) _exit(write(t[1], "f", 1) != 1);
    v("rfork RFFDG : descripteurs copies", p > 0 && fini_bien(p) && read(t[0], &c, 1) == 1 && c == 'f');
    p = rfork(RFPROC | RFCFDG);
    if (!p) _exit(fcntl(t[1], F_GETFD) != -1 || fcntl(1, F_GETFD) != -1);
    v("rfork RFCFDG : table vide", p > 0 && fini_bien(p));
    v("rfork RFCFDG : le pere garde les siens", write(t[1], "g", 1) == 1 && read(t[0], &c, 1) == 1 && c == 'g');
    p = rfork(RFPROC | RFFDG | RFNOWAIT);
    if (!p) {
        usleep(50000);
        c = getppid() == 1 ? 'o' : 'n';
        _exit(write(t[1], &c, 1) != 1);
    }
    v("rfork RFNOWAIT : pas de fils a attendre", p > 0 && waitpid(p, &d, 0) == -1 && errno == ECHILD);
    v("rfork RFNOWAIT : adopte par init", read(t[0], &c, 1) == 1 && c == 'o');
    p = fork();
    if (!p) _exit(!(!rfork(RFCFDG) && fcntl(0, F_GETFD) == -1));
    v("rfork sans RFPROC : ferme ses descripteurs", fini_bien(p));
    close(t[0]); close(t[1]);
}

static void essais_descripteurs(void)
{
    int a = open("/dev/null", O_RDONLY), b = dup(a), c = dup(a);
    errno = 0;
    v("close_range : plage", a > 2 && !close_range(a, b, 0) && fcntl(a, F_GETFD) == -1 && fcntl(b, F_GETFD) == -1
      && fcntl(c, F_GETFD) == 0);
    v("close_range : CLOEXEC", !close_range(c, ~0u, CLOSE_RANGE_CLOEXEC) && fcntl(c, F_GETFD) == FD_CLOEXEC);
    v("close_range : plage a l'envers", close_range(5, 4, 0) == -1 && errno == EINVAL);
    closefrom(c);
    v("closefrom", fcntl(c, F_GETFD) == -1 && fcntl(2, F_GETFD) >= 0);
    fflush(stdout);
    pid_t p = fork();
    if (!p) _exit(issetugid() || setuid(1000) || !issetugid());
    v("issetugid : apres un changement d'identite", fini_bien(p) && !issetugid());
}

static volatile sig_atomic_t recu;
static void note_signal(int s) { recu = s; }

static void essais_procctl(void)
{
    struct procctl_reaper_status e;
    int t[2], v1, v2;
    pid_t p, petit = 0;
    errno = 0;
    v("procctl : commande inconnue", procctl(P_PID, 0, 99, &v1) == -1 && errno == EINVAL);
    v("procctl : processus inconnu", procctl(P_PID, 30000, PROC_TRACE_STATUS, &v1) == -1 && errno == ESRCH);
    v("procctl : etat de depart", !procctl(P_PID, 0, PROC_REAP_STATUS, &e) && !(e.rs_flags & REAPER_STATUS_OWNED)
      && !procctl(P_PID, 0, PROC_TRACE_STATUS, &v1) && !v1
      && !procctl(P_PID, 0, PROC_NO_NEW_PRIVS_STATUS, &v2) && v2 == PROC_NO_NEW_PRIVS_DISABLE);
    v("faucheur : acquis", !procctl(P_PID, 0, PROC_REAP_ACQUIRE, NULL));
    v("faucheur : deja acquis", procctl(P_PID, 0, PROC_REAP_ACQUIRE, NULL) == -1 && errno == EBUSY);
    v("pipe", !pipe(t));
    fflush(stdout);
    p = fork();
    if (!p) {                           /* le fils laisse un petit-fils orphelin */
        pid_t q = fork();
        if (!q) { pause(); _exit(0); }
        _exit(write(t[1], &q, sizeof q) != sizeof q);
    }
    v("faucheur : fils termine", fini_bien(p) && read(t[0], &petit, sizeof petit) == sizeof petit);
    v("faucheur : etat", !procctl(P_PID, 0, PROC_REAP_STATUS, &e) && e.rs_flags & REAPER_STATUS_OWNED
      && e.rs_reaper == getpid() && e.rs_children == 1 && e.rs_descendants == 1);
    struct procctl_reaper_kill k = { SIGTERM, 0, 0, 0 };
    v("faucheur : tue les descendants", !procctl(P_PID, 0, PROC_REAP_KILL, &k) && k.rk_killed == 1 && k.rk_fpid == -1);
    int etat = 0;
    v("faucheur : recueille l'orphelin", waitpid(petit, &etat, 0) == petit && WIFSIGNALED(etat) && WTERMSIG(etat) == SIGTERM);
    v("faucheur : plus personne a tuer", procctl(P_PID, 0, PROC_REAP_KILL, &k) == -1 && errno == ESRCH);
    v("faucheur : rendu", !procctl(P_PID, 0, PROC_REAP_RELEASE, NULL));

    /* le signal a la mort du pere : le petit-fils l'ecrit dans le tube */
    fflush(stdout);
    p = fork();
    if (!p) {
        int pret[2];
        char c = 0;
        if (pipe(pret)) _exit(1);
        if (!fork()) {
            int s = SIGUSR1, lu = 0;
            sigset_t bloque, vide;
            signal(SIGUSR1, note_signal);
            sigemptyset(&vide); sigemptyset(&bloque); sigaddset(&bloque, SIGUSR1);
            sigprocmask(SIG_BLOCK, &bloque, NULL);
            procctl(P_PID, 0, PROC_PDEATHSIG_CTL, &s);
            procctl(P_PID, 0, PROC_PDEATHSIG_STATUS, &lu);
            if (write(pret[1], "p", 1) != 1) _exit(1);
            while (!recu) sigsuspend(&vide);
            c = lu == SIGUSR1 ? 'm' : 'n';
            _exit(write(t[1], &c, 1) != 1);
        }
        close(pret[1]);
        _exit(read(pret[0], &c, 1) != 1);
    }
    char c = 0;
    v("signal a la mort du pere", fini_bien(p) && read(t[0], &c, 1) == 1 && c == 'm');
    close(t[0]); close(t[1]);

    fflush(stdout);
    p = fork();
    if (!p) {
        int d = PROC_TRACE_CTL_DISABLE_EXEC, n = PROC_NO_NEW_PRIVS_ENABLE, n0 = PROC_NO_NEW_PRIVS_DISABLE;
        _exit(!(!procctl(P_PID, 0, PROC_TRACE_CTL, &d) && !procctl(P_PID, 0, PROC_TRACE_STATUS, &v1) && v1 == -1
                && syscall(SYS_ptrace, PT_TRACEME, 0, 0) == -1 && errno == EPERM
                && !procctl(P_PID, 0, PROC_NO_NEW_PRIVS_CTL, &n)
                && procctl(P_PID, 0, PROC_NO_NEW_PRIVS_CTL, &n0) == -1 && errno == EINVAL));
    }
    v("trace et privileges interdits", fini_bien(p));
    fflush(stdout);
    p = fork();
    if (!p) _exit(!(!setuid(1000) && procctl(P_PID, getppid(), PROC_TRACE_STATUS, &v1) == -1 && errno == EPERM));
    v("procctl : autre utilisateur refuse", fini_bien(p));
}
