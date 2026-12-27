#define MAGIE 0x53454d41u
#define EN_ERREUR(e) do { errno = (e); return -1; } while (0)
int __retire_objet(const char *);
static int delai_bon(const struct timespec *t) { return t->tv_nsec >= 0 && t->tv_nsec < 1000000000; }

/* ---------- semaphores ---------- */
int sem_init(sem_t *s, int partage, unsigned v)
{
    if (v > SEM_VALUE_MAX) EN_ERREUR(EINVAL);
    *s = (sem_t){ v, 0, partage, MAGIE };
    return 0;
}
