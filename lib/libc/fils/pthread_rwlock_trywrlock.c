int pthread_rwlock_trywrlock(pthread_rwlock_t *l) { return prend_rw(l, 1, 1, NULL); }
