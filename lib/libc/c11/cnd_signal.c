int cnd_signal(cnd_t *c) { return c11(pthread_cond_signal(c)); }
