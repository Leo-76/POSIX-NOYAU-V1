wchar_t *wcspbrk(const wchar_t *s, const wchar_t *e) { s += wcscspn(s, e); return *s ? (wchar_t *)s : NULL; }
