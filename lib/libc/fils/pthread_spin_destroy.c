int pthread_spin_destroy(pthread_spinlock_t *s) { return s->mot ? EBUSY : 0; }
