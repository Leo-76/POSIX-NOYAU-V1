size_t wcsftime(wchar_t *d, size_t n, const wchar_t *m, const struct tm *t)
{
    char *e = etroit(m), *x = e && n ? malloc(n) : NULL;
    size_t r = x ? strftime(x, n, e, t) : 0;
    for (size_t i = 0; r && i <= r; i++) d[i] = (unsigned char)x[i];
    free(e); free(x);
    return r;
}
