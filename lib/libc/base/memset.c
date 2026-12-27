void *memset(void *d, int v, size_t n) { char *a = d; while (n--) *a++ = (char)v; return d; }
