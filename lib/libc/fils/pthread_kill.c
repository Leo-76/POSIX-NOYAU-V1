int pthread_kill(pthread_t t, int s)
{
    struct __fil *f = (struct __fil *)t;
    if (s < 0 || s >= NSIG || s == SIGANNULE) return EINVAL;
    if (!connu(f)) return ESRCH;
    if (f->fini) return 0;
    long r = __brut(SYS_tkill, f->tid, s, 0);
    return r < 0 ? (int)-r : 0;
}
