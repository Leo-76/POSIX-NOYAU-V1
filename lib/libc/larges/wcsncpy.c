wchar_t *wcsncpy(wchar_t *d, const wchar_t *s, size_t n)
{
    size_t l = wcsnlen(s, n);
    wmemcpy(d, s, l); wmemset(d + l, 0, n - l);
    return d;
}
