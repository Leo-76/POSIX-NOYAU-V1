int pthread_mutex_trylock(pthread_mutex_t *m)
{
    if (m->type < 0) return EINVAL;
    int tid = MOI->tid;
    if (m->robuste) {
        if (m->incoherent == 2) return ENOTRECOVERABLE;
        liste_robuste();
    }
    if (!echange_si(&m->mot, 0, 1)) { if (m->robuste) return robuste_pris(m, tid); m->proprio = tid; m->compte = 1; return 0; }
    if (m->type == PTHREAD_MUTEX_RECURSIVE && m->proprio == tid) { m->compte++; return 0; }
    return EBUSY;
}
