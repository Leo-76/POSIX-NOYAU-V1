size_t wcslcat(wchar_t *d, const wchar_t *s, size_t n)
{
    size_t l = wcsnlen(d, n);
    return l == n ? n + wcslen(s) : l + wcslcpy(d + l, s, n - l);
}
