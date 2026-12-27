size_t wcsnrtombs(char *restrict d, const wchar_t **restrict s, size_t larges, size_t n, mbstate_t *restrict e)
{
    const wchar_t *p = *s;
    size_t i = 0;
    for (; i < larges && (!d || i < n); i++) {
        if ((unsigned)p[i] > 255) { if (d) *s = p + i; errno = EILSEQ; return (size_t)-1; }
        if (d) d[i] = (char)p[i];
        if (!p[i]) { if (d) *s = NULL; return i; }
    }
    if (d) *s += i;
    return i;
}
