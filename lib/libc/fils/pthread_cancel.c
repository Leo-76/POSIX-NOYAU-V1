int pthread_cancel(pthread_t t)
{
    struct __fil *f = (struct __fil *)t;
    if (!connu(f) || f->fini) return ESRCH;
    f->annule = 1;
    if (f == MOI) { if (f->type_annul == PTHREAD_CANCEL_ASYNCHRONOUS) __point_annulation(); return 0; }
    __brut(SYS_tkill, f->tid, SIGANNULE, 0);
    return 0;
}
