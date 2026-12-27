wchar_t *wcsncat(wchar_t *d, const wchar_t *s, size_t n)
{
    wchar_t *f = d + wcslen(d); size_t l = wcsnlen(s, n);
    wmemcpy(f, s, l); f[l] = 0;
    return d;
}
