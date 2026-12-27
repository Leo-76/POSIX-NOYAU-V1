int mtx_trylock(mtx_t *m) { return c11(pthread_mutex_trylock(m)); }
