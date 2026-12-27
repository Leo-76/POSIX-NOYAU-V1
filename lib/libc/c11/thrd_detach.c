int thrd_detach(thrd_t t) { return c11(pthread_detach(t)); }
