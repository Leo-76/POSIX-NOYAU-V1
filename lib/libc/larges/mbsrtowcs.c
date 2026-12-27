size_t mbsrtowcs(wchar_t *d, const char **s, size_t n, mbstate_t *e)
{
    (void)e;
    size_t i = 0;
    if (!d) return strlen(*s);
    for (; i < n; i++) {
        d[i] = (unsigned char)(*s)[i];
        if (!d[i]) { *s = NULL; return i; }
    }
    *s += i;
    return i;
}
