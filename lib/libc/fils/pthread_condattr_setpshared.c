int pthread_condattr_setpshared(pthread_condattr_t *a, int v) { if (v != 0 && v != 1) return EINVAL; a->pshared = v; return 0; }
