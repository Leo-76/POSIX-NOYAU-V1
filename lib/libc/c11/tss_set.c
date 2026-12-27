int tss_set(tss_t k, void *v) { return c11(pthread_setspecific(k, v)); }
