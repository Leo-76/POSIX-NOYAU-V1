int pthread_rwlock_unlock(pthread_rwlock_t *l)
{
    __verrou(&l->mot);
    if (l->ecrivain) l->ecrivain = 0; else if (l->lecteurs) l->lecteurs--;
    l->seq++;
    __deverrou(&l->mot);
    reveille(&l->seq, 128);
    return 0;
}
