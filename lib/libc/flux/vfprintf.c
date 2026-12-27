int vfprintf(FILE *f, const char *m, va_list a)
{
    char t[1024], *p = t;
    va_list b; __builtin_va_copy(b, a);
    int n = vsnprintf(t, sizeof t, m, a);
    if (n > (int)sizeof t - 1) {
        if ((p = malloc((size_t)n + 1))) vsnprintf(p, (size_t)n + 1, m, b);
        else p = t, n = sizeof t - 1;
    }
    va_end(b);
    int r = !n || fwrite(p, 1, n, f) == (size_t)n ? n : -1;
    if (p != t) free(p);
    return r;
}
