int pthread_attr_destroy(pthread_attr_t *a) { if (!a->initialise) return EINVAL; a->initialise = 0; return 0; }
