int pthread_spin_unlock(pthread_spinlock_t *s) { __deverrou(&s->mot); return 0; }
