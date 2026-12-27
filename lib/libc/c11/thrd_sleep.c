int thrd_sleep(const struct timespec *d, struct timespec *reste) { int avant = errno, r = nanosleep(d, reste); if (!r) return 0; r = errno == EINTR ? -1 : -2; errno = avant; return r; }
