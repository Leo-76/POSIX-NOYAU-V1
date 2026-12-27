int nanosleep(const struct timespec *t, struct timespec *r) { BLOQUANT(int, S2(nanosleep, t, r)); }
