void *memchr(const void *s, int c, size_t n) { const u8 *p = s; for (; n; n--, p++) if (*p == (u8)c) return (void *)p; return NULL; }
