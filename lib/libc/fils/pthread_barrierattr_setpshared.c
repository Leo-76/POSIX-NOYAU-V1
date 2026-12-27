int pthread_barrierattr_setpshared(pthread_barrierattr_t *a, int v) { if (v != 0 && v != 1) return EINVAL; a->pshared = v; return 0; }
