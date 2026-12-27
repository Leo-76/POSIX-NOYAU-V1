int pthread_barrier_wait(pthread_barrier_t *b)
{
    __verrou(&b->mot);
    if (++b->arrives == b->total) {
        b->arrives = 0; b->tour++;
        __deverrou(&b->mot);
        reveille(&b->tour, 128);
        return PTHREAD_BARRIER_SERIAL_THREAD;
    }
    u32 tour = b->tour;
    __deverrou(&b->mot);
    while (__atomic_load_n(&b->tour, __ATOMIC_SEQ_CST) == tour) __futex(&b->tour, FUTEX_WAIT, tour, NULL);
    return 0;
}
