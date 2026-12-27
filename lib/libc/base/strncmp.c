int strncmp(const char *a, const char *b, size_t n) { for (; n; n--, a++, b++) if (*a != *b || !*a) return (u8)*a - (u8)*b; return 0; }
