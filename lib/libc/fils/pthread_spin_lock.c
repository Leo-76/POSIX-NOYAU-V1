int pthread_spin_lock(pthread_spinlock_t *s) { prend_mot(&s->mot, NULL); return 0; }
