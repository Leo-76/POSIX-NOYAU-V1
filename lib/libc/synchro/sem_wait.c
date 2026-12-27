static int essaie(sem_t *s)
{
    u32 v = __atomic_load_n(&s->valeur, __ATOMIC_SEQ_CST);
    while (v) if (__atomic_compare_exchange_n(&s->valeur, &v, v - 1, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) return 1;
    return 0;
}
static int attend(sem_t *s, const struct timespec *echeance)
{
    if (s->magie != MAGIE) EN_ERREUR(EINVAL);
    __point_annulation();
    for (;;) {
        if (essaie(s)) return 0;
        struct timespec r, *d = NULL;
        if (echeance) {
            if (!delai_bon(echeance)) EN_ERREUR(EINVAL);
            if (!__reste(CLOCK_REALTIME, echeance, &r)) EN_ERREUR(ETIMEDOUT);
            d = &r;
        }
        __atomic_add_fetch(&s->attentes, 1, __ATOMIC_SEQ_CST);
        __entre_point();
        int e = __futex(&s->valeur, FUTEX_WAIT | (d ? 0 : FUTEX_RELANCE), 0, d);
        __sort_point();
        __atomic_sub_fetch(&s->attentes, 1, __ATOMIC_SEQ_CST);
        if (e == -EINTR) EN_ERREUR(EINTR);
    }
}
int sem_wait(sem_t *s) { return attend(s, NULL); }
