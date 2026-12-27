static int vdp(int fd, const char *f, va_list a)
{
    char t[1024], *p = t;
    va_list b; __builtin_va_copy(b, a);
    int n = vsnprintf(t, sizeof t, f, a);
    if (n > (int)sizeof t - 1) {
        if ((p = malloc((size_t)n + 1))) vsnprintf(p, (size_t)n + 1, f, b);
        else p = t, n = sizeof t - 1;
    }
    va_end(b);
    int r = write(fd, p, n) == n ? n : -1;
    if (p != t) free(p);
    return r;
}
int dprintf(int fd, const char *f, ...) { va_list a; va_start(a, f); int r = vdp(fd, f, a); va_end(a); return r; }
