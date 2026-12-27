int utimensat(int d, const char *p, const struct timespec t[2], int f)
{
    if (!p) { errno = EINVAL; return -1; }
    return (int)A(utimensat, d, p, t, f, 0);
}
