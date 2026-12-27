int pthread_detach(pthread_t t)
{
    struct __fil *f = (struct __fil *)t;
    __verrou(&liste);
    int e = !connu(f) ? ESRCH : f->detache || f->joint ? EINVAL : 0;
    if (!e) f->detache = 1;
    __deverrou(&liste);
    return e;
}
