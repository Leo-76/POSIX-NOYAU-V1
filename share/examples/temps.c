/* temps : horloge monotone, nanosleep et une minuterie POSIX qui envoie SIGALRM */
#include <signal.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

static volatile sig_atomic_t coups;

static void coup(int s)
{
    (void)s;
    coups++;
}

static long ms(const struct timespec *a, const struct timespec *b)
{
    return (b->tv_sec - a->tv_sec) * 1000 + (b->tv_nsec - a->tv_nsec) / 1000000;
}

int main(void)
{
    struct timespec debut, fin, pause_courte = { 0, 100 * 1000000 };
    struct sigaction a = { 0 };
    sigset_t bloque, avant;
    a.sa_handler = coup;
    sigemptyset(&a.sa_mask);
    sigaction(SIGALRM, &a, NULL);

    clock_gettime(CLOCK_MONOTONIC, &debut);
    nanosleep(&pause_courte, NULL);
    clock_gettime(CLOCK_MONOTONIC, &fin);
    printf("pause d'au moins 100 ms : %s\n", ms(&debut, &fin) >= 100 ? "oui" : "non");

    sigemptyset(&bloque);
    sigaddset(&bloque, SIGALRM);
    sigprocmask(SIG_BLOCK, &bloque, &avant);
    struct sigevent ev = { 0 };
    struct itimerspec it = { { 0, 50 * 1000000 }, { 0, 50 * 1000000 } };
    timer_t minuterie;
    ev.sigev_notify = SIGEV_SIGNAL;
    ev.sigev_signo = SIGALRM;
    if (timer_create(CLOCK_MONOTONIC, &ev, &minuterie) || timer_settime(minuterie, 0, &it, NULL)) { perror("minuterie"); return 1; }
    while (coups < 5) sigsuspend(&avant);
    timer_delete(minuterie);
    printf("5 coups de minuterie\n");
    return 0;
}
