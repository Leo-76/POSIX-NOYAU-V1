/* init de mesure : lance /bin/t<n> l'un apres l'autre et ecrit le code de sortie */
#include <libc.h>
extern const int nb_tests;
int main(void)
{
    /* le lanceur reste prioritaire : un test en boucle SCHED_FIFO doit pouvoir etre arrete */
    struct sched_param haute = { 99 }, normale = { 0 };
    sched_setscheduler(0, SCHED_FIFO, &haute);
    setvbuf(stdout, NULL, _IONBF, 0);
    open("/dev/console", O_RDWR); dup(0); dup(0);
    for (int i = 0; i < nb_tests; i++) {
        char p[32]; snprintf(p, sizeof p, "/bin/t%d", i);
        printf("\n@@DEBUT %d\n", i);
        pid_t f = fork();
        if (f == 0) { sched_setscheduler(0, SCHED_OTHER, &normale); setsid(); chdir("/tmp"); execl(p, p, (char *)0); _exit(126); }
        int st = 0, t; pid_t r = 0;
        for (t = 0; t < 30 && (r = waitpid(f, &st, WNOHANG)) == 0; t++) sleep(1);
        if (r == 0) { kill(-f, SIGKILL); kill(f, SIGKILL); waitpid(f, &st, 0); printf("\n@@FIN %d delai\n", i); }
        else if (WIFEXITED(st)) printf("\n@@FIN %d code %d\n", i, WEXITSTATUS(st));
        else printf("\n@@FIN %d signal %d\n", i, WTERMSIG(st));
        kill(-1, SIGKILL);                                  /* les processus laisses par l'essai */
        while (waitpid(-1, &st, 0) > 0) { }
    }
    printf("\n@@TOUT\n");
    for (;;) sleep(100);
}
