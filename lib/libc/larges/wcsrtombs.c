size_t wcsrtombs(char *d, const wchar_t **s, size_t n, mbstate_t *e)
{
    (void)e;
    const wchar_t *w = *s;
    for (size_t i = 0; !d || i < n; i++) {
        if ((unsigned)w[i] > 255) { if (d) *s = w + i; errno = EILSEQ; return (size_t)-1; }
        if (d) d[i] = (char)w[i];
        if (!w[i]) { if (d) *s = NULL; return i; }
    }
    *s = w + n;
    return n;
}
