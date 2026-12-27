int cnd_broadcast(cnd_t *c) { return c11(pthread_cond_broadcast(c)); }
