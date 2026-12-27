char *strpbrk(const char *s, const char *e) { s += strcspn(s, e); return *s ? (char *)s : NULL; }
