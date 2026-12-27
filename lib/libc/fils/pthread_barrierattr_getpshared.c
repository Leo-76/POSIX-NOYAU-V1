int pthread_barrierattr_getpshared(const pthread_barrierattr_t *a, int *v) { *v = a->pshared; return 0; }
