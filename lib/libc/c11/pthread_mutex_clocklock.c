/* ---------- attentes sur l'horloge choisie : l'echeance est reportee sur l'horloge temps reel ---------- */
/* rend 0 si l'echeance, lue sur l'horloge h, est passee ; sinon met dans "reel" la meme en temps reel */
static int reporte(clockid_t h, const struct timespec *fin, struct timespec *reel)
{
    struct timespec ici;
    clock_gettime(h, &ici);
    long s = fin->tv_sec - ici.tv_sec, ns = fin->tv_nsec - ici.tv_nsec;
    if (ns < 0) ns += 1000000000, s--;
    int reste = s > 0 || (!s && ns > 0);
    clock_gettime(CLOCK_REALTIME, reel);
    if (reste) { reel->tv_sec += s; if ((reel->tv_nsec += ns) >= 1000000000) reel->tv_nsec -= 1000000000, reel->tv_sec++; }
    return reste;
}
static int horloge_connue(clockid_t h, const struct timespec *t) { return (h == CLOCK_REALTIME || h == CLOCK_MONOTONIC) && t->tv_nsec >= 0 && t->tv_nsec < 1000000000; }
#define ATTEND(essai) do { if (!horloge_connue(h, t)) return EINVAL; struct timespec r; int e, reste; \
    do { reste = reporte(h, t, &r); e = (essai); } while (e == ETIMEDOUT && reste && reporte(h, t, &r)); return e; } while (0)
int pthread_mutex_clocklock(pthread_mutex_t *m, clockid_t h, const struct timespec *t) { ATTEND(pthread_mutex_timedlock(m, &r)); }
