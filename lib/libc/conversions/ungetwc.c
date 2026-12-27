wint_t ungetwc(wint_t c, FILE *f) { return c == WEOF || c > 255 || ungetc(c, f) == EOF ? WEOF : c; }
