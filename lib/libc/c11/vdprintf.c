int vdprintf(int fd, const char *m, va_list a)
{
    char *t;
    int n = vasprintf(&t, m, a);
    if (n < 0) return -1;
    for (int i = 0; i < n; ) { ssize_t k = write(fd, t + i, n - i); if (k <= 0) { free(t); return -1; } i += k; }
    free(t);
    return n;
}
