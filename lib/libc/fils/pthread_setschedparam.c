int pthread_setschedparam(pthread_t t, int pol, const struct sched_param *p)
{
    struct __fil *f = (struct __fil *)t;
    if (!connu(f) || f->fini) return ESRCH;
    if (pol < 0) return EINVAL;
    long r = __brut(SYS_fil_sched, f->tid, pol, p->sched_priority);
    return r < 0 ? (int)-r : 0;
}
