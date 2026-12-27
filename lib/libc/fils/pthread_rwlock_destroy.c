int pthread_rwlock_destroy(pthread_rwlock_t *l) { return l->lecteurs || l->ecrivain ? EBUSY : 0; }
