/* ---------- mutex ---------- */
int pthread_mutexattr_init(pthread_mutexattr_t *a) { *a = (pthread_mutexattr_t){ 0, 0, 0, 99, 1 }; return 0; }
