int pthread_barrier_destroy(pthread_barrier_t *b) { return b->arrives ? EBUSY : 0; }
