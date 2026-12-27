wchar_t *wcsrchr(const wchar_t *s, wchar_t c) { for (size_t i = wcslen(s) + 1; i--;) if (s[i] == c) return (wchar_t *)s + i; return NULL; }
