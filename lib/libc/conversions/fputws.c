int fputws(const wchar_t *s, FILE *f) { while (*s) if (fputwc(*s++, f) == WEOF) return -1; return 0; }
