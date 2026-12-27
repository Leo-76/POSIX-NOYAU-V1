int pthread_rwlock_timedrdlock(pthread_rwlock_t *l, const struct timespec *t) { return prend_rw(l, 0, 0, t); }
