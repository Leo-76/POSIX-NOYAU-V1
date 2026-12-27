int sem_trywait(sem_t *s) { if (s->magie != MAGIE) EN_ERREUR(EINVAL); if (!essaie(s)) EN_ERREUR(EAGAIN); return 0; }
