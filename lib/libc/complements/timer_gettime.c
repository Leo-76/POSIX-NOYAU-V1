int timer_gettime(timer_t t, struct itimerspec *v) { return S2(timer_gettime, t, v); }
