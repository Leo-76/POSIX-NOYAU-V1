int pthread_key_delete(pthread_key_t k) { if (k >= NCLES || !cles[k].prise) return EINVAL; cles[k].prise = 0; return 0; }
