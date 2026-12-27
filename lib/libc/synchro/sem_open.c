static struct { sem_t *s; ino_t ino; int refs; } ouverts[64];
static u32 verrou_sem;
sem_t *sem_open(const char *nom, int drapeaux, ...)
{
    char c[PATH_MAX]; int e = __nom_objet("/dev/sem", nom, c);
    if (e) { errno = e; return SEM_FAILED; }
    mode_t mode = 0; unsigned v = 0;
    if (drapeaux & O_CREAT) {
        va_list a; va_start(a, drapeaux); mode = va_arg(a, int); v = va_arg(a, unsigned); va_end(a);
        if (v > SEM_VALUE_MAX) { errno = EINVAL; return SEM_FAILED; }
        /* l'objet est prepare a part puis nomme d'un coup */
        char t[PATH_MAX]; snprintf(t, sizeof t, "/dev/sem/.%d.%d", (int)getpid(), (int)pthread_self() & 0xffffff);
        sem_t s; sem_init(&s, 1, v);
        int f = open(t, O_WRONLY | O_CREAT | O_TRUNC, mode);
        if (f < 0) return SEM_FAILED;
        write(f, &s, sizeof s); close(f);
        int lie = link(t, c), err = errno;
        unlink(t);
        if (lie && (err != EEXIST || (drapeaux & O_EXCL))) { errno = err; return SEM_FAILED; }
    }
    int f = open(c, O_RDWR);
    if (f < 0) return SEM_FAILED;
    struct stat st; fstat(f, &st);
    __verrou(&verrou_sem);
    int libre = -1;
    sem_t *r = SEM_FAILED;
    for (int i = 0; i < 64; i++) {
        if (ouverts[i].refs && ouverts[i].ino == st.st_ino) { ouverts[i].refs++; r = ouverts[i].s; break; }
        if (!ouverts[i].refs && libre < 0) libre = i;
    }
    if (!r && libre >= 0) {
        void *m = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE, MAP_SHARED, f, 0);
        if (m != MAP_FAILED) ouverts[libre].s = r = m, ouverts[libre].ino = st.st_ino, ouverts[libre].refs = 1;
    } else if (!r) errno = EMFILE;
    __deverrou(&verrou_sem);
    close(f);
    return r;
}
