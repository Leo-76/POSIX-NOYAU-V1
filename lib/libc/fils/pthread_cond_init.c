int pthread_cond_init(pthread_cond_t *c, const pthread_condattr_t *a)
{
    if (a && !a->initialise) return EINVAL;
    *c = (pthread_cond_t){ 0, 0, a ? a->horloge : CLOCK_REALTIME, a ? a->pshared : 0 };
    return 0;
}
