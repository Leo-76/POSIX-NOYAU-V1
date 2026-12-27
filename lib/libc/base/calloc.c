void *calloc(size_t a, size_t b) { if (b && a > (size_t)-1 / b) return NULL; void *p = malloc(a * b); if (p) memset(p, 0, a * b); return p; }
