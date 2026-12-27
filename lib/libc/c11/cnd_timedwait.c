int cnd_timedwait(cnd_t *c, mtx_t *m, const struct timespec *t) { return c11(pthread_cond_timedwait(c, m, t)); }
