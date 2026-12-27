int pthread_rwlock_clockrdlock(pthread_rwlock_t *l, clockid_t h, const struct timespec *t) { ATTEND(pthread_rwlock_timedrdlock(l, &r)); }
