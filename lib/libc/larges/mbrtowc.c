size_t mbrtowc(wchar_t *w, const char *s, size_t n, mbstate_t *e)
{
    (void)e;
    if (!s) return 0;
    if (!n) return (size_t)-2;
    if (w) *w = (unsigned char)*s;
    return *s != 0;
}
