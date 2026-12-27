static char *etroit(const wchar_t *s)
{
    size_t n = wcslen(s);
    char *d = malloc(n + 1);
    for (size_t i = 0; d && i <= n; i++) { if ((unsigned)s[i] > 255) { free(d); errno = EILSEQ; return NULL; } d[i] = s[i]; }
    return d;
}
int vfwprintf(FILE *f, const wchar_t *m, va_list a)
{
    char *e = etroit(m);
    if (!e) return -1;
    int r = vfprintf(f, e, a);
    free(e);
    return r;
}
