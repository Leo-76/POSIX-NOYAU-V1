int vfwscanf(FILE *f, const wchar_t *m, va_list a)
{
    char *e = etroit(m);
    if (!e) return EOF;
    int r = vfscanf(f, e, a);
    free(e);
    return r;
}
