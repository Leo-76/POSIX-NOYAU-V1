int swscanf(const wchar_t *s, const wchar_t *m, ...) { va_list a; va_start(a, m); int r = vswscanf(s, m, a); va_end(a); return r; }
