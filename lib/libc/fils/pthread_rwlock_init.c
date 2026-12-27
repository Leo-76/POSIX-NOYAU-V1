int pthread_rwlock_init(pthread_rwlock_t *l, const pthread_rwlockattr_t *a) { *l = (pthread_rwlock_t){ 0, 0, 0, 0, 0, a ? a->pshared : 0 }; return 0; }
