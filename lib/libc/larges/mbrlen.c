size_t mbrlen(const char *s, size_t n, mbstate_t *e) { return mbrtowc(NULL, s, n, e); }
