/* ---------- verrous lecteurs-redacteur ---------- */
int pthread_rwlockattr_init(pthread_rwlockattr_t *a) { *a = (pthread_rwlockattr_t){ 0, 1 }; return 0; }
