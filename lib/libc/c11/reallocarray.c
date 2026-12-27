void *reallocarray(void *p, size_t n, size_t t) { if (t && n > (size_t)-1 / t) { errno = ENOMEM; return NULL; } size_t total = n * t; return realloc(p, total ? total : 1); }
