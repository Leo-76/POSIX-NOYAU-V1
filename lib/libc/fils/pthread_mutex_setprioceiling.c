int pthread_mutex_setprioceiling(pthread_mutex_t *m, int p, int *avant)
{
    if (p < 1 || p > 99) return EINVAL;
    int e = pthread_mutex_lock(m);
    if (e) return e;
    if (avant) *avant = m->plafond;
    m->plafond = p;
    return pthread_mutex_unlock(m);
}
