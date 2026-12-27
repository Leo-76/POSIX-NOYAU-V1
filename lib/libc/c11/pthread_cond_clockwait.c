int pthread_cond_clockwait(pthread_cond_t *c, pthread_mutex_t *m, clockid_t h, const struct timespec *t)
{
    if (!horloge_connue(h, t)) return EINVAL;
    struct timespec r;
    reporte(CLOCK_REALTIME, t, &r);
    reporte(h, t, &r);
    int horloge = c->horloge;
    c->horloge = CLOCK_REALTIME;
    int e = pthread_cond_timedwait(c, m, &r);
    c->horloge = horloge;
    return e == ETIMEDOUT && reporte(h, t, &r) ? 0 : e;       /* 0 : reveil sans signal, permis */
}
