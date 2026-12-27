int pthread_rwlockattr_getpshared(const pthread_rwlockattr_t *a, int *v) { *v = a->pshared; return 0; }
