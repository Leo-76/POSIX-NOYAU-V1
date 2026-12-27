int pthread_condattr_getpshared(const pthread_condattr_t *a, int *v) { *v = a->pshared; return 0; }
