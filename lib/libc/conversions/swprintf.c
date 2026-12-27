int swprintf(wchar_t *d, size_t n, const wchar_t *m, ...) { va_list a; va_start(a, m); int r = vswprintf(d, n, m, a); va_end(a); return r; }
