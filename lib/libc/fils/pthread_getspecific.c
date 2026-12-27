void *pthread_getspecific(pthread_key_t k) { return k < NCLES && cles[k].prise ? MOI->valeurs[k] : NULL; }
