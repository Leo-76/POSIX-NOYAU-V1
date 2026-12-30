/* signaux : sigaction, masque, sigsuspend ; un fils envoie SIGUSR1 puis SIGTERM a son pere */
#include <signal.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

static volatile sig_atomic_t usr1, fin;

static void recu(int s)
{
    if (s == SIGUSR1) usr1++;
    else fin = 1;
}

int main(void)
{
    struct sigaction a = { 0 };
    sigset_t bloques, avant;
    a.sa_handler = recu;
    sigemptyset(&a.sa_mask);
    sigaction(SIGUSR1, &a, NULL);
    sigaction(SIGTERM, &a, NULL);
    sigemptyset(&bloques);
    sigaddset(&bloques, SIGUSR1);
    sigaddset(&bloques, SIGTERM);
    sigprocmask(SIG_BLOCK, &bloques, &avant);   /* aucun signal ne se perd avant l'attente */
    pid_t fils = fork();
    if (fils < 0) { perror("fork"); return 1; }
    if (!fils) {
        kill(getppid(), SIGUSR1);
        sleep(1);
        kill(getppid(), SIGTERM);
        _exit(0);
    }
    while (!fin) sigsuspend(&avant);
    waitpid(fils, NULL, 0);
    printf("SIGUSR1 recu %d fois, puis SIGTERM\n", (int)usr1);
    return usr1 != 1;
}
