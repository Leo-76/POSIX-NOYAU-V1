/* les redacteurs en attente passent devant les nouveaux lecteurs */
static int prend_rw(pthread_rwlock_t *l, int ecriture, int essai, const struct timespec *echeance)
{
    int tid = MOI->tid, e = 0, inscrit = 0;
    __verrou(&l->mot);
    for (;;) {
        if (l->ecrivain == tid) { e = EDEADLK; break; }
        if (ecriture ? !l->ecrivain && !l->lecteurs : !l->ecrivain && !l->attente_e) {
            if (ecriture) l->ecrivain = tid; else l->lecteurs++;
            break;
        }
        if (essai) { e = EBUSY; break; }
        struct timespec r, *d = NULL;
        if (echeance) {
            if (echeance->tv_nsec < 0 || echeance->tv_nsec >= 1000000000) { e = EINVAL; break; }
            if (!__reste(CLOCK_REALTIME, echeance, &r)) { e = ETIMEDOUT; break; }
            d = &r;
        }
        if (ecriture && !inscrit) inscrit = 1, l->attente_e++;
        u32 vu = l->seq;
        __deverrou(&l->mot);
        __futex(&l->seq, FUTEX_WAIT, vu, d);
        __verrou(&l->mot);
    }
    if (inscrit) l->attente_e--;
    if (e && inscrit) l->seq++, reveille(&l->seq, 128);
    __deverrou(&l->mot);
    return e;
}
