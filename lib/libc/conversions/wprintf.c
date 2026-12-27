int wprintf(const wchar_t *m, ...) { va_list a; va_start(a, m); int r = vfwprintf(stdout, m, a); va_end(a); return r; }
