int tss_create(tss_t *k, tss_dtor_t d) { return c11(pthread_key_create(k, d)); }
