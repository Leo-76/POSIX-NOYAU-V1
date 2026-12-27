int cnd_init(cnd_t *c) { return c11(pthread_cond_init(c, NULL)); }
