int thrd_join(thrd_t t, int *r) { void *v; int e = pthread_join(t, &v); if (!e && r) *r = (int)(long)v; return c11(e); }
