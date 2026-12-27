int pthread_attr_setschedparam(pthread_attr_t *a, const struct sched_param *p)
{
    if (p->sched_priority < 0 || p->sched_priority > 99) return EINVAL;
    a->param = *p;
    return 0;
}
