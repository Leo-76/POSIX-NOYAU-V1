int pthread_rwlockattr_setpshared(pthread_rwlockattr_t *a, int v) { if (v != 0 && v != 1) return EINVAL; a->pshared = v; return 0; }
