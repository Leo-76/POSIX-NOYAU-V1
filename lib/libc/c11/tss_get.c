void *tss_get(tss_t k) { return pthread_getspecific(k); }
