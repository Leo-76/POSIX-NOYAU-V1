/* ---------- caracteres larges (locale C : un octet) ---------- */
size_t mbsnrtowcs(wchar_t *restrict d, const char **restrict s, size_t octets, size_t n, mbstate_t *restrict e)
{
    const unsigned char *p = (const unsigned char *)*s;
    size_t i = 0;
    for (; i < octets && (!d || i < n); i++) {
        if (d) d[i] = p[i];
        if (!p[i]) { if (d) *s = NULL; return i; }
    }
    if (d) *s += i;
    return i;
}
