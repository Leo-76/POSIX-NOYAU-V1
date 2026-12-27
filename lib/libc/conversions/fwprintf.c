int fwprintf(FILE *f, const wchar_t *m, ...) { va_list a; va_start(a, m); int r = vfwprintf(f, m, a); va_end(a); return r; }
