int pthread_getcpuclockid(pthread_t t, clockid_t *h)
{
    struct __fil *f = (struct __fil *)t;
    if (!connu(f) || f->fini) return ESRCH;
    *h = 1000 + f->tid;
    return 0;
}
