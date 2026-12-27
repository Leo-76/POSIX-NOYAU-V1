int pthread_condattr_setclock(pthread_condattr_t *a, clockid_t h) { if (h != CLOCK_REALTIME && h != CLOCK_MONOTONIC) return EINVAL; a->horloge = h; return 0; }
