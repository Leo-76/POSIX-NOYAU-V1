/* mutex robustes : chaque fil tient la liste de ceux qu'il a pris ; le noyau la parcourt s'il disparait */
static void liste_robuste(void)
{
    struct __fil *f = MOI;
    /* apres fork, la liste heritee designe des mutex tenus par le pere */
    if (f->robustes && ((pthread_mutex_t *)(f->robustes - __builtin_offsetof(pthread_mutex_t, maillon)))->proprio != f->tid) f->robustes = 0;
    __brut(SYS_set_robust_list, (long)&f->robustes, 0, 0);
}
static int robuste_pris(pthread_mutex_t *m, int tid)
{
    if (m->incoherent == 2) { __deverrou(&m->mot); return ENOTRECOVERABLE; }
    m->proprio = tid; m->compte = 1;
    m->maillon.ecart = (int)((char *)&m->maillon - (char *)&m->mot);
    m->maillon.suiv = MOI->robustes; MOI->robustes = (unsigned long)&m->maillon;
    if (m->maillon.mort) { m->maillon.mort = 0; m->incoherent = 1; }
    return m->incoherent ? EOWNERDEAD : 0;
}
int pthread_mutex_consistent(pthread_mutex_t *m)
{
    if (!m->robuste || m->incoherent != 1 || m->proprio != MOI->tid) return EINVAL;
    m->incoherent = 0;
    return 0;
}
