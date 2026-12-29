int mbtowc(wchar_t *w, const char *s, size_t n)
{
    if (!s) return 0;
    mbstate_t e = { 0, 0 };
    size_t r = mbrtowc(w, s, n, &e);
    return r == (size_t)-1 || r == (size_t)-2 ? -1 : (int)r;
}
