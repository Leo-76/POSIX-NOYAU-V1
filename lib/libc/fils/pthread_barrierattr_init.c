/* ---------- barrieres et verrous actifs ---------- */
int pthread_barrierattr_init(pthread_barrierattr_t *a) { a->pshared = 0; return 0; }
