int sched_rr_get_interval(pid_t p, struct timespec *t) { return S2(sched_rr_get_interval, p, t); }
