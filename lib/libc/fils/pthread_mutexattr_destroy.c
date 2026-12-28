int pthread_mutexattr_destroy(pthread_mutexattr_t *a) { if (!a || !a->initialise) return EINVAL; a->initialise = 0; return 0; }
