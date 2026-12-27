int mblen(const char *s, size_t n) { if (!s) return 0; return !n ? -1 : *s != 0; }
