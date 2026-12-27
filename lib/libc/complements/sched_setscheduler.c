int sched_setscheduler(pid_t p, int o, const struct sched_param *s) { return S3(sched_setscheduler, p, o, s); }
