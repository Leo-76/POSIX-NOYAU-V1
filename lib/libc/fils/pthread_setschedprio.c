int pthread_setschedprio(pthread_t t, int prio)
{
    int pol; struct sched_param p;
    int e = pthread_getschedparam(t, &pol, &p);
    if (e) return e;
    p.sched_priority = prio;
    return pthread_setschedparam(t, pol, &p);
}
