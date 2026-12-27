#define S2(n, a, b) syscall(SYS_##n, (long)(a), (long)(b), 0)

int clock_gettime(clockid_t h, struct timespec *t)
{
    if (h < 1000) return S2(clock_gettime, h, t);
    int r = S2(fil_temps, h - 1000, t);
    if (r && errno == ESRCH) errno = EINVAL;
    return r;
}
