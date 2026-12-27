int pthread_mutex_getprioceiling(const pthread_mutex_t *m, int *p) { *p = m->plafond; return 0; }
