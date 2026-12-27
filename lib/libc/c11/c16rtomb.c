size_t c16rtomb(char *s, char16_t c, mbstate_t *e) { return wcrtomb(s, s ? (wchar_t)c : 0, e); }
