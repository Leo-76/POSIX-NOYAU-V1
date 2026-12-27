int posix_spawnattr_getschedparam(const posix_spawnattr_t *a, struct sched_param *p) { *p = a->param; return 0; }
