int posix_spawnattr_setschedpolicy(posix_spawnattr_t *a, int p)
{
    if (p != SCHED_OTHER && p != SCHED_FIFO && p != SCHED_RR) return EINVAL;
    a->politique = p;
    return 0;
}
