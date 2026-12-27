/* rend le numero d'erreur et ne touche pas errno */
int clock_nanosleep(clockid_t h, int f, const struct timespec *d, struct timespec *reste)
{
    int avant = errno, e = 0;
    struct timespec t = *d, ici;
    if ((h != CLOCK_REALTIME && h != CLOCK_MONOTONIC) || d->tv_nsec < 0 || d->tv_nsec >= 1000000000) return EINVAL;
    if ((f & TIMER_ABSTIME) && h == CLOCK_REALTIME) {
        if (syscall(SYS_nanosleep, (long)d, 0, 1)) e = errno;
        errno = avant;
        return e;
    }
    if (f & TIMER_ABSTIME) {
        clock_gettime(h, &ici);
        t.tv_sec -= ici.tv_sec; t.tv_nsec -= ici.tv_nsec;
        if (t.tv_nsec < 0) t.tv_sec--, t.tv_nsec += 1000000000;
        if (t.tv_sec < 0) return 0;
        reste = NULL;
    }
    if (nanosleep(&t, reste)) e = errno;
    errno = avant;
    return e;
}
