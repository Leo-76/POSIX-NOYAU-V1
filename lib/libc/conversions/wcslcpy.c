size_t wcslcpy(wchar_t *d, const wchar_t *s, size_t n)
{
    size_t l = wcslen(s);
    if (n) { size_t k = l < n ? l : n - 1; wmemcpy(d, s, k); d[k] = 0; }
    return l;
}
