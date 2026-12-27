/* verrou interne a trois etats : 0 libre, 1 pris, 2 pris et attendu */
static u32 echange_si(u32 *m, u32 attendu, u32 neuf)
{
    __atomic_compare_exchange_n(m, &attendu, neuf, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    return attendu;
}
/* 0, ETIMEDOUT ou EINVAL ; echeance NULL : sans limite */
static int prend_mot(u32 *m, const struct timespec *echeance)
{
    u32 c = echange_si(m, 0, 1);
    if (!c) return 0;
    if (c != 2) c = __atomic_exchange_n(m, 2, __ATOMIC_SEQ_CST);
    while (c) {
        struct timespec r, *d = NULL;
        if (echeance) {
            if (echeance->tv_nsec < 0 || echeance->tv_nsec >= 1000000000) return EINVAL;
            if (!__reste(CLOCK_REALTIME, echeance, &r)) return ETIMEDOUT;
            d = &r;
        }
        __futex(m, FUTEX_WAIT, 2, d);
        c = __atomic_exchange_n(m, 2, __ATOMIC_SEQ_CST);
    }
    return 0;
}
void __verrou(u32 *m) { prend_mot(m, NULL); }
