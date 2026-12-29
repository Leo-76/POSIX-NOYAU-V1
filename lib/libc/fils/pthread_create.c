static void installe_annulation(void)
{
    static int fait;
    if (fait) return;
    struct sigaction a = { annulation, 0, 0, 0 };
    sigaction(SIGANNULE, &a, NULL);
    fait = 1;
}
int pthread_create(pthread_t *id, const pthread_attr_t *a, void *(*fn)(void *), void *arg)
{
    pthread_attr_t d;
    if (!a) pthread_attr_init(&d), a = &d;
    else if (!a->initialise) return EINVAL;
    if (a->herite == PTHREAD_EXPLICIT_SCHED) {
        int p = a->param.sched_priority;
        if (a->politique == SCHED_OTHER ? p != 0 : p < 1 || p > 99) return EINVAL;
        if (a->politique != SCHED_OTHER && geteuid()) return EPERM;
    }
    installe_annulation();
    __verrou(&liste); ramasse(); __deverrou(&liste);
    size_t struct_t = (sizeof(struct __fil) + 63) & ~63UL;
    size_t tls = place_tls();
    size_t total = a->pile ? struct_t + tls : ((a->garde + PAGE_TAILLE - 1) & ~(size_t)(PAGE_TAILLE - 1)) + ((a->pile_taille + struct_t + tls + PAGE_TAILLE - 1) & ~(size_t)(PAGE_TAILLE - 1));
    int avant = errno;
    char *m = mmap(NULL, total, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    errno = avant;
    if (m == MAP_FAILED) return EAGAIN;
    if (!a->pile && a->garde) mprotect(m, (a->garde + PAGE_TAILLE - 1) & ~(size_t)(PAGE_TAILLE - 1), PROT_NONE);
    struct __fil *f = (struct __fil *)(m + total - struct_t);
    copie_tls(f);
    f->soi = f; f->depart = fn; f->arg = arg; f->projection = m; f->taille = total;
    f->detache = a->detache; f->explicite = a->herite == PTHREAD_EXPLICIT_SCHED; f->politique = a->politique; f->prio = a->param.sched_priority;
    __brut(SYS_sigprocmask, SIG_BLOCK, 0, (long)&f->masque);
    u64 sommet = a->pile ? (u64)a->pile + a->pile_taille : (u64)f - tls;
    struct fil_args args = { (void (*)(void *))depart, f, (void *)((sommet & ~15UL) - 8), f };
    __verrou(&liste);
    int i = 0;
    while (i < 128 && vivants[i]) i++;
    if (i == 128) { __deverrou(&liste); rend(f); return EAGAIN; }
    vivants[i] = f; nb_fils++;
    *id = (pthread_t)f;
    sigset_t tout = ~0UL, ancien;
    __brut(SYS_sigprocmask, SIG_BLOCK, (long)&tout, (long)&ancien);    /* le fils pose son masque lui-meme */
    long r = __brut(SYS_fil_cree, (long)&args, (long)&f->tid, 0);
    __brut(SYS_sigprocmask, SIG_SETMASK, (long)&ancien, 0);
    if (r < 0) { vivants[i] = NULL; nb_fils--; __deverrou(&liste); rend(f); return r == -EINVAL ? EINVAL : EAGAIN; }
    __deverrou(&liste);
    return 0;
}
