int vswprintf(wchar_t *d, size_t n, const wchar_t *m, va_list a)
{
    char *e = etroit(m), *t = NULL;
    if (!e) return -1;
    int r = vasprintf(&t, e, a);
    free(e);
    if (r < 0) return -1;
    if ((size_t)r >= n) { if (n) d[0] = 0; free(t); errno = EOVERFLOW; return -1; }
    for (int i = 0; i <= r; i++) d[i] = (unsigned char)t[i];
    free(t);
    return r;
}
