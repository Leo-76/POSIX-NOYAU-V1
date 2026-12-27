char *strncat(char *d, const char *s, size_t n) { char *f = d + strlen(d); while (n-- && *s) *f++ = *s++; *f = 0; return d; }
