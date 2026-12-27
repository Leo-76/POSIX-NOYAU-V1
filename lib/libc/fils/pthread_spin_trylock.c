int pthread_spin_trylock(pthread_spinlock_t *s) { return echange_si(&s->mot, 0, 1) ? EBUSY : 0; }
