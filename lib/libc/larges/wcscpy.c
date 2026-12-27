wchar_t *wcscpy(wchar_t *d, const wchar_t *s) { return wmemcpy(d, s, wcslen(s) + 1); }
