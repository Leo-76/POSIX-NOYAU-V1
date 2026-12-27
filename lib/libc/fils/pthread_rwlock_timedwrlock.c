int pthread_rwlock_timedwrlock(pthread_rwlock_t *l, const struct timespec *t) { return prend_rw(l, 1, 0, t); }
