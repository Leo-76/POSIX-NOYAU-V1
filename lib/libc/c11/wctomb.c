int wctomb(char *s, wchar_t w) { if (!s) return 0; return (int)wcrtomb(s, w, NULL); }
