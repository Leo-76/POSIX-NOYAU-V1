size_t strftime_l(char *restrict d, size_t n, const char *restrict f, const struct tm *restrict t, locale_t l) { return strftime(d, n, f, t); }
