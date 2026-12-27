int pthread_rwlock_tryrdlock(pthread_rwlock_t *l) { return prend_rw(l, 0, 1, NULL); }
