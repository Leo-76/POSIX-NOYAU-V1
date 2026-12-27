int pthread_cond_wait(pthread_cond_t *c, pthread_mutex_t *m) { return attend_cond(c, m, NULL); }
