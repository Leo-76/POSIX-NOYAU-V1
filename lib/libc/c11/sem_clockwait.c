int sem_clockwait(sem_t *s, clockid_t h, const struct timespec *t)
{
    if (!horloge_connue(h, t)) { errno = EINVAL; return -1; }
    struct timespec r;
    int v, reste, avant = errno;
    do { reste = reporte(h, t, &r); v = sem_timedwait(s, &r); } while (v && errno == ETIMEDOUT && reste && reporte(h, t, &r));
    if (!v) errno = avant;
    return v;
}
