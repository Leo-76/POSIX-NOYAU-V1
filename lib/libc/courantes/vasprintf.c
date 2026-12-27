int vasprintf(char **d, const char *f, va_list a)
{
    va_list b;
    va_copy(b, a);
    int n = vsnprintf(NULL, 0, f, b);
    va_end(b);
    if (n < 0 || !(*d = malloc((size_t)n + 1))) { *d = NULL; return -1; }
    return vsnprintf(*d, (size_t)n + 1, f, a);
}
