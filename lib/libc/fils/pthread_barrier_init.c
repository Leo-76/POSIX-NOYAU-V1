int pthread_barrier_init(pthread_barrier_t *b, const pthread_barrierattr_t *a, unsigned n)
{
    if (!n) return EINVAL;
    if (b->total == n && b->arrives) return EBUSY;
    *b = (pthread_barrier_t){ 0, 0, n, 0, 0, a ? a->pshared : 0 };
    return 0;
}
