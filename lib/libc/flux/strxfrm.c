size_t strxfrm(char *d, const char *s, size_t n) { size_t l = strlen(s); if (n) { strncpy(d, s, n - 1); d[n - 1] = 0; } return l; }
