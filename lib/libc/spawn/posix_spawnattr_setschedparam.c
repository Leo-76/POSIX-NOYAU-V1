int posix_spawnattr_setschedparam(posix_spawnattr_t *a, const struct sched_param *p) { a->param = *p; return 0; }
