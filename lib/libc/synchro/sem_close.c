int sem_close(sem_t *s)
{
    for (int i = 0; i < 64; i++) if (ouverts[i].refs && ouverts[i].s == s) {
        if (!--ouverts[i].refs) munmap(s, sizeof *s);
        return 0;
    }
    EN_ERREUR(EINVAL);
}
