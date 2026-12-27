int utime(const char *p, const struct utimbuf *t) { return S2(utime, p, t); }
