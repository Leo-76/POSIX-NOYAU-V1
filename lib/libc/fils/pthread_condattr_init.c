/* ---------- variables de condition ---------- */
int pthread_condattr_init(pthread_condattr_t *a) { *a = (pthread_condattr_t){ CLOCK_REALTIME, 0, 1 }; return 0; }
