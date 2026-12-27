wint_t fputwc(wchar_t c, FILE *f) { if ((unsigned)c > 255) { errno = EILSEQ; return WEOF; } return fputc(c, f) == EOF ? WEOF : (wint_t)c; }
