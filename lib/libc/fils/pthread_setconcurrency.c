int pthread_setconcurrency(int n) { if (n < 0) return EINVAL; concurrence = n; return 0; }
