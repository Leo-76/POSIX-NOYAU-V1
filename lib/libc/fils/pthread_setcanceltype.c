int pthread_setcanceltype(int t, int *avant)
{
    if (t != PTHREAD_CANCEL_DEFERRED && t != PTHREAD_CANCEL_ASYNCHRONOUS) return EINVAL;
    struct __fil *m = MOI;
    if (avant) *avant = m->type_annul;
    m->type_annul = t;
    if (t == PTHREAD_CANCEL_ASYNCHRONOUS) __point_annulation();
    return 0;
}
