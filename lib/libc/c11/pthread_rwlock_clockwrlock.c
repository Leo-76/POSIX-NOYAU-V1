int pthread_rwlock_clockwrlock(pthread_rwlock_t *l, clockid_t h, const struct timespec *t) { ATTEND(pthread_rwlock_timedwrlock(l, &r)); }
