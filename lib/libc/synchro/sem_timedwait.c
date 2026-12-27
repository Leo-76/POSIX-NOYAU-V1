int sem_timedwait(sem_t *s, const struct timespec *t) { return attend(s, t); }
