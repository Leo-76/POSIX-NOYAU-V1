long syscall(long n, long a, long b, long c)
{
    long r = __brut(n, a, b, c);
    if (r < 0 && r > -4096) { errno = (int)-r; return -1; }
    return r;
}
