int cnd_wait(cnd_t *c, mtx_t *m) { return c11(pthread_cond_wait(c, m)); }
