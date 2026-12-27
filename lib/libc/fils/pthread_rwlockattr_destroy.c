int pthread_rwlockattr_destroy(pthread_rwlockattr_t *a) { if (!a->initialise) return EINVAL; a->initialise = 0; return 0; }
