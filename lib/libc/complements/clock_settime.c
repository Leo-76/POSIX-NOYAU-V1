int clock_settime(clockid_t h, const struct timespec *t) { return S2(clock_settime, h, t); }
