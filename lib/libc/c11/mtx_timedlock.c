int mtx_timedlock(mtx_t *m, const struct timespec *t) { return c11(pthread_mutex_timedlock(m, t)); }
