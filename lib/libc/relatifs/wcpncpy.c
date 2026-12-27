wchar_t *wcpncpy(wchar_t *restrict d, const wchar_t *restrict s, size_t n)
{
    size_t l = wcsnlen(s, n);
    wmemcpy(d, s, l); wmemset(d + l, 0, n - l);
    return d + l;
}
