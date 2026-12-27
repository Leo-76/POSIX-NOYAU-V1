int sem_getvalue(sem_t *s, int *v) { if (s->magie != MAGIE) EN_ERREUR(EINVAL); *v = s->valeur; return 0; }
