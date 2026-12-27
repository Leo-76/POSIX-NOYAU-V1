static void abandonne_join(void *f) { ((struct __fil *)f)->joint = 0; }
int pthread_join(pthread_t t, void **retour)
{
    struct __fil *f = (struct __fil *)t, *m = MOI;
    __point_annulation();
    __verrou(&liste);
    int e = !connu(f) ? ESRCH : f == m ? EDEADLK : f->detache || f->joint ? EINVAL : 0;
    if (!e) f->joint = 1;
    __deverrou(&liste);
    if (e) return e;
    pthread_cleanup_push(abandonne_join, f);
    __entre_point();
    int tid;
    while ((tid = __atomic_load_n(&f->tid, __ATOMIC_SEQ_CST))) __futex((u32 *)&f->tid, FUTEX_WAIT, tid, NULL);
    __sort_point();
    pthread_cleanup_pop(0);
    if (retour) *retour = f->retour;
    __verrou(&liste); oublie(f); __deverrou(&liste);
    rend(f);
    return 0;
}
