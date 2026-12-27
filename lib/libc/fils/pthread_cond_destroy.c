int pthread_cond_destroy(pthread_cond_t *c) { return c->attentes ? EBUSY : 0; }
