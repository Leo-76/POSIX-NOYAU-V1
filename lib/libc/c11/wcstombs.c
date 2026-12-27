size_t wcstombs(char *d, const wchar_t *s, size_t n) { return wcsrtombs(d, &s, n, NULL); }
