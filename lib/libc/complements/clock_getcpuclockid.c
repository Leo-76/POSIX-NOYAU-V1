int clock_getcpuclockid(pid_t p, clockid_t *h)
{
    if (p && p != getpid()) return kill(p, 0) ? ESRCH : EPERM;
    *h = CLOCK_PROCESS_CPUTIME_ID;
    return 0;
}
