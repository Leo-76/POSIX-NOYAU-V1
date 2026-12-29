int prctl(int option, ...)
{
    va_list l;
    va_start(l, option);
    unsigned long a = va_arg(l, unsigned long);
    va_end(l);
    return (int)A(prctl, option, a, 0, 0, 0);
}
/* System V : semop avec un delai, par essais toutes les 10 ms (semncnt ne compte pas cette attente) */
int semtimedop(int id, struct sembuf *op, size_t n, const struct timespec *delai)
{
    if (!delai) return semop(id, op, n);
    if (delai->tv_sec < 0 || delai->tv_nsec < 0 || delai->tv_nsec >= 1000000000 || !n || n > SEMOPM) { errno = EINVAL; return -1; }
    struct sembuf essai[SEMOPM];
    for (size_t i = 0; i < n; i++) essai[i] = op[i], essai[i].sem_flg |= IPC_NOWAIT;
    long reste = delai->tv_sec * 100 + (delai->tv_nsec + 9999999) / 10000000;
    for (;;) {
        int avant = errno;
        if (!semop(id, essai, n)) return 0;
        if (errno != EAGAIN) return -1;
        for (size_t i = 0; i < n; i++) if (op[i].sem_flg & IPC_NOWAIT) return -1;
        if (reste-- <= 0) return -1;
        errno = avant;
        struct timespec pas = { 0, 10000000 };
        if (nanosleep(&pas, NULL)) return -1;
    }
}
