int select(int n, fd_set *l, fd_set *e, fd_set *x, struct timeval *d)
{
    struct timespec t;
    if (d) {
        if (d->tv_sec < 0 || d->tv_usec < 0) { errno = EINVAL; return -1; }
        t.tv_sec = d->tv_sec + d->tv_usec / 1000000; t.tv_nsec = d->tv_usec % 1000000 * 1000;
    }
    return pselect(n, l, e, x, d ? &t : NULL, NULL);
}
