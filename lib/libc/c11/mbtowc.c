int mbtowc(wchar_t *w, const char *s, size_t n) { if (!s) return 0; if (!n) return -1; if (w) *w = (unsigned char)*s; return *s != 0; }
