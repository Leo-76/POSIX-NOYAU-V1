int pthread_mutex_unlock(pthread_mutex_t *m)
{
    if (m->type < 0) return EINVAL;
    if (m->type != PTHREAD_MUTEX_NORMAL || m->robuste) {
        if (!m->mot || m->proprio != MOI->tid) return EPERM;
        if (--m->compte) return 0;
    }
    if (m->robuste) {
        unsigned long *p = &MOI->robustes;
        while (*p && *p != (unsigned long)&m->maillon) p = &((struct maillon_robuste *)*p)->suiv;
        if (*p) *p = m->maillon.suiv;
        if (m->incoherent) {                /* rendu sans pthread_mutex_consistent : inutilisable */
            m->incoherent = 2; m->proprio = 0;
            __atomic_store_n(&m->mot, 0, __ATOMIC_SEQ_CST);
            reveille(&m->mot, 1000);
            return 0;
        }
    }
    m->proprio = 0;
    __deverrou(&m->mot);
    return 0;
}
