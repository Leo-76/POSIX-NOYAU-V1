int pthread_setspecific(pthread_key_t k, const void *v)
{
    if (k >= NCLES || !cles[k].prise) return EINVAL;
    MOI->valeurs[k] = (void *)v;
    return 0;
}
