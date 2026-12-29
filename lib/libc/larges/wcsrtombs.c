size_t wcsrtombs(char *d, const wchar_t **s, size_t n, mbstate_t *e)
{
    (void)e;
    const wchar_t *w = *s;
    if (__loc_utf8()) {
        size_t fait = 0;
        for (;; w++) {
            char t[4]; size_t r = wcrtomb(t, *w, NULL);
            if (r == (size_t)-1) { if (d) *s = w; return r; }
            if (d) { if (fait + r > n) { *s = w; return fait; } memcpy(d + fait, t, r); }
            if (!*w) { if (d) *s = NULL; return fait; }
            fait += r;
        }
    }
    for (size_t i = 0; !d || i < n; i++) {
        if ((unsigned)w[i] > 255) { if (d) *s = w + i; errno = EILSEQ; return (size_t)-1; }
        if (d) d[i] = (char)w[i];
        if (!w[i]) { if (d) *s = NULL; return i; }
    }
    *s = w + n;
    return n;
}
