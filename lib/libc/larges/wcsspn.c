size_t wcsspn(const wchar_t *s, const wchar_t *e) { size_t n = 0; while (s[n] && wcschr(e, s[n])) n++; return n; }
