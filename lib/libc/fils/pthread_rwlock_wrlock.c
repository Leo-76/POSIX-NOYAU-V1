int pthread_rwlock_wrlock(pthread_rwlock_t *l) { return prend_rw(l, 1, 0, NULL); }
