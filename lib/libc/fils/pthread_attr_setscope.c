int pthread_attr_setscope(pthread_attr_t *a, int s) { return s == PTHREAD_SCOPE_SYSTEM ? 0 : s == PTHREAD_SCOPE_PROCESS ? ENOTSUP : EINVAL; }
