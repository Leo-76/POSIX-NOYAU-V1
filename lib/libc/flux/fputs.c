int fputs(const char *s, FILE *f) { size_t n = strlen(s); return !n || fwrite(s, 1, n, f) == n ? 0 : EOF; }
