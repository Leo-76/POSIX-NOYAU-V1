size_t mbsrtowcs(wchar_t *d, const char **s, size_t n, mbstate_t *e)
{
    (void)e;
    size_t i = 0;
    if (__loc_utf8()) {
        const char *p = *s;
        for (;;) {
            wchar_t w; size_t r = mbrtowc(&w, p, 4, NULL);
            if (r == (size_t)-1 || r == (size_t)-2) { errno = EILSEQ; *s = p; return (size_t)-1; }
            if (d) { if (i == n) { *s = p; return i; } d[i] = w; }
            if (!w) { if (d) *s = NULL; return i; }
            p += r; i++;
        }
    }
    if (!d) return strlen(*s);
    for (; i < n; i++) {
        d[i] = (unsigned char)(*s)[i];
        if (!d[i]) { *s = NULL; return i; }
    }
    *s += i;
    return i;
}
