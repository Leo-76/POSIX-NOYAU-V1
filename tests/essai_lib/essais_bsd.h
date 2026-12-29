/* essais des appels de sys/bsd, inclus par essai_lib.c (v, total et bons viennent de lui) */
#include <sys/unistd.h>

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
