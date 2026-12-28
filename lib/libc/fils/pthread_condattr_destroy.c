int pthread_condattr_destroy(pthread_condattr_t *a) { if (!a || !a->initialise) return EINVAL; a->initialise = 0; return 0; }
