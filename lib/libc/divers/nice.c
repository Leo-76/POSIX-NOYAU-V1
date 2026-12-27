int nice(int n)
{
    errno = 0;
    int v = getpriority(PRIO_PROCESS, 0);
    if (errno) return -1;
    if (setpriority(PRIO_PROCESS, 0, v + n)) { if (errno == EACCES) errno = EPERM; return -1; }
    return getpriority(PRIO_PROCESS, 0);
}
