int sem_post(sem_t *s)
{
    if (s->magie != MAGIE) EN_ERREUR(EINVAL);
    if (s->valeur >= SEM_VALUE_MAX) EN_ERREUR(EOVERFLOW);
    __atomic_add_fetch(&s->valeur, 1, __ATOMIC_SEQ_CST);
    if (s->attentes) __futex(&s->valeur, FUTEX_WAKE, 1, NULL);
    return 0;
}
