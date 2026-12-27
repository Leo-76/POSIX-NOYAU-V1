size_t wcsxfrm(wchar_t *d, const wchar_t *s, size_t n) { size_t l = wcslen(s); if (l < n) wmemcpy(d, s, l + 1); return l; }
