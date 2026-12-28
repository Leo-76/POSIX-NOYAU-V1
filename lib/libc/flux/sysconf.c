/* ---------- configuration, locale, sauts ---------- */
long sysconf(int n)
{
    static const long v[] = { ARG_MAX, 64, CLK_TCK, NGROUPS_MAX, OPEN_MAX, FOPEN_MAX, 7, 1, 1, _POSIX_VERSION };
    switch (n) {
    case _SC_REALTIME_SIGNALS: case _SC_TIMERS: case _SC_MONOTONIC_CLOCK: case _SC_PRIORITY_SCHEDULING: return 200112L;
    case _SC_RTSIG_MAX: return RTSIG_MAX;
    case _SC_SIGQUEUE_MAX: return SIGQUEUE_MAX;
    case _SC_TIMER_MAX: return TIMER_MAX;
    case _SC_DELAYTIMER_MAX: return DELAYTIMER_MAX;
    case _SC_PAGESIZE: return PAGE_TAILLE;
    case _SC_NPROCESSORS_CONF: case _SC_NPROCESSORS_ONLN: return 1;
    case _SC_THREAD_STACK_MIN: return PTHREAD_STACK_MIN;
    case _SC_THREAD_THREADS_MAX: return PTHREAD_THREADS_MAX;
    case _SC_THREAD_KEYS_MAX: return PTHREAD_KEYS_MAX;
    case _SC_THREAD_DESTRUCTOR_ITERATIONS: return PTHREAD_DESTRUCTOR_ITERATIONS;
    case _SC_SEM_NSEMS_MAX: return -1;      /* pas de limite */
    case _SC_SEM_VALUE_MAX: return 32767;
    case _SC_MQ_OPEN_MAX: return 32;
    case _SC_MQ_PRIO_MAX: return 32768;
    case _SC_AIO_MAX: return 64;
    case _SC_AIO_LISTIO_MAX: return 64;
    case _SC_AIO_PRIO_DELTA_MAX: return 0;
    }
    if (n >= _SC_THREADS && n <= _SC_THREAD_ATTR_STACKSIZE) return 200112L;
    if (n < 0 || n > _SC_VERSION) { errno = EINVAL; return -1; }
    return v[n];
}
