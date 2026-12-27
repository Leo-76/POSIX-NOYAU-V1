char *strstr(const char *s, const char *m) { size_t n = strlen(m); for (;; s++) { if (!strncmp(s, m, n)) return (char *)s; if (!*s) return NULL; } }
