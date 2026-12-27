int mtx_lock(mtx_t *m) { return c11(pthread_mutex_lock(m)); }
