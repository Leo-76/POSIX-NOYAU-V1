int pthread_setcancelstate(int e, int *avant)
{
    if (e != PTHREAD_CANCEL_ENABLE && e != PTHREAD_CANCEL_DISABLE) return EINVAL;
    struct __fil *m = MOI;
    if (avant) *avant = m->etat_annul;
    m->etat_annul = e;
    if (m->type_annul == PTHREAD_CANCEL_ASYNCHRONOUS) __point_annulation();
    return 0;
}
