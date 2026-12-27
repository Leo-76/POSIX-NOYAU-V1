static long conf(int n)
{
    static const long v[] = { 32767, 255, 1024, NAME_MAX, PATH_MAX - 1, PIPE_BUF, 1, 1, _POSIX_VDISABLE };
    if (n < 0 || n > _PC_VDISABLE) { errno = EINVAL; return -1; }
    return v[n];
}
long pathconf(const char *p, int n) { struct stat s; return stat(p, &s) ? -1 : conf(n); }
