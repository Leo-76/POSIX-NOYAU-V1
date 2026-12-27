/* ---------- chaines et utilitaires ---------- */
size_t strspn(const char *s, const char *e) { size_t n = 0; while (s[n] && strchr(e, s[n])) n++; return n; }
