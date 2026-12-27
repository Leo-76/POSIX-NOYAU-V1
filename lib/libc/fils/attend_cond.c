static int attend_cond(pthread_cond_t *c, pthread_mutex_t *m, const struct timespec *echeance)
{
    if (echeance && (echeance->tv_nsec < 0 || echeance->tv_nsec >= 1000000000)) return EINVAL;
    __point_annulation();
    u32 vu = c->seq, compte = m->compte;
    __atomic_add_fetch(&c->attentes, 1, __ATOMIC_SEQ_CST);
    if (m->type != PTHREAD_MUTEX_NORMAL) m->compte = 1;
    int e = pthread_mutex_unlock(m);
    if (e) { __atomic_sub_fetch(&c->attentes, 1, __ATOMIC_SEQ_CST); return e; }
    struct __fil *moi = MOI;
    while (__atomic_load_n(&c->seq, __ATOMIC_SEQ_CST) == vu) {
        if (moi->annule && moi->etat_annul == PTHREAD_CANCEL_ENABLE) break;
        /* attente bornee : une annulation arrivee juste avant de dormir est revue */
        struct timespec r = { 0, 50000000 }, reste;
        if (echeance) {
            if (!__reste(c->horloge, echeance, &reste)) { e = ETIMEDOUT; break; }
            if (!reste.tv_sec && reste.tv_nsec < r.tv_nsec) r = reste;
        }
        if (__futex(&c->seq, FUTEX_WAIT, vu, &r) == -EINTR) break;     /* reveil intempestif permis */
    }
    __atomic_sub_fetch(&c->attentes, 1, __ATOMIC_SEQ_CST);
    prend_mot(&m->mot, NULL);
    m->proprio = moi->tid; m->compte = compte;
    __point_annulation();
    return e;
}
