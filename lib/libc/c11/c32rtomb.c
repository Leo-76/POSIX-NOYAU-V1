size_t c32rtomb(char *s, char32_t c, mbstate_t *e) { return wcrtomb(s, s ? (wchar_t)c : 0, e); }
