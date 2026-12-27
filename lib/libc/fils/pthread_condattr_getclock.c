int pthread_condattr_getclock(const pthread_condattr_t *a, clockid_t *h) { *h = a->horloge; return 0; }
