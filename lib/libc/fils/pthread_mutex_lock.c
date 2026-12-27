static int prend_mutex(pthread_mutex_t *m, const struct timespec *echeance)
{
    if (m->type < 0) return EINVAL;
    int tid = MOI->tid;
    if ((m->type != PTHREAD_MUTEX_NORMAL || m->robuste) && m->mot && m->proprio == tid) {
        if (m->type == PTHREAD_MUTEX_NORMAL) return EDEADLK;
        if (m->type == PTHREAD_MUTEX_ERRORCHECK) return EDEADLK;
        m->compte++;
        return 0;
    }
    if (m->robuste) {
        if (m->incoherent == 2) return ENOTRECOVERABLE;
        liste_robuste();
    }
    int e = prend_mot(&m->mot, echeance);
    if (!e && m->robuste) return robuste_pris(m, tid);
    if (!e) m->proprio = tid, m->compte = 1;
    return e;
}
int pthread_mutex_lock(pthread_mutex_t *m) { return prend_mutex(m, NULL); }
