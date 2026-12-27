int wscanf(const wchar_t *m, ...) { va_list a; va_start(a, m); int r = vfwscanf(stdin, m, a); va_end(a); return r; }
