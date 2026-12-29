size_t wcrtomb(char *s, wchar_t w, mbstate_t *e)
{
    (void)e;
    if (!s) return 1;
    if (__loc_utf8()) {
        unsigned v = w;
        if (v < 0x80) { *s = v; return 1; }
        if ((v >= 0xd800 && v < 0xe000) || v > 0x10ffff) { errno = EILSEQ; return (size_t)-1; }
        int n = v < 0x800 ? 2 : v < 0x10000 ? 3 : 4;
        for (int i = n - 1; i > 0; i--, v >>= 6) s[i] = 0x80 | (v & 63);
        s[0] = (0xf00 >> n) | v;
        return n;
    }
    if ((unsigned)w > 255) { errno = EILSEQ; return (size_t)-1; }
    *s = (char)w;
    return 1;
}
