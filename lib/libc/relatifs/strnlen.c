size_t strnlen(const char *s, size_t n) { size_t l = 0; while (l < n && s[l]) l++; return l; }
