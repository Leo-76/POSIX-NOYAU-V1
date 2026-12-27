int clock_getres(clockid_t h, struct timespec *t) { return S2(clock_getres, h, t); }
