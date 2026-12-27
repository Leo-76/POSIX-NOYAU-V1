int pthread_mutex_timedlock(pthread_mutex_t *m, const struct timespec *t) { return prend_mutex(m, t); }
