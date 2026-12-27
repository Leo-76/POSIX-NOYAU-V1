wchar_t *wcsstr(const wchar_t *s, const wchar_t *m)
{
    size_t l = wcslen(m);
    for (;; s++) { if (!wcsncmp(s, m, l)) return (wchar_t *)s; if (!*s) return NULL; }
}
