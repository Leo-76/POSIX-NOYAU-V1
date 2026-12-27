int sem_destroy(sem_t *s) { if (s->magie != MAGIE) EN_ERREUR(EINVAL); if (s->attentes) EN_ERREUR(EBUSY); s->magie = 0; return 0; }
