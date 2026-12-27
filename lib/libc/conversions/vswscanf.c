int vswscanf(const wchar_t *s, const wchar_t *m, va_list a)
{
    char *t = etroit(s), *e = etroit(m);
    int r = t && e ? vsscanf(t, e, a) : EOF;
    free(t); free(e);
    return r;
}
