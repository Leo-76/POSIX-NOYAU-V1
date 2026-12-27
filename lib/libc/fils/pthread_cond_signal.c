static int signale(pthread_cond_t *c, int n) { __atomic_add_fetch(&c->seq, 1, __ATOMIC_SEQ_CST); if (c->attentes) reveille(&c->seq, n); return 0; }
int pthread_cond_signal(pthread_cond_t *c) { return signale(c, 1); }
