int pthread_attr_getschedparam(const pthread_attr_t *a, struct sched_param *p) { *p = a->param; return 0; }
