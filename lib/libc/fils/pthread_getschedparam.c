int pthread_getschedparam(pthread_t t, int *pol, struct sched_param *p)
{
    struct __fil *f = (struct __fil *)t;
    if (!connu(f) || f->fini) return ESRCH;
    long r = __brut(SYS_fil_sched, f->tid, -1, 0);
    if (r < 0) return (int)-r;
    *pol = r & 255; p->sched_priority = (int)(r >> 8);
    return 0;
}
