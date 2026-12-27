int pthread_rwlock_rdlock(pthread_rwlock_t *l) { return prend_rw(l, 0, 0, NULL); }
