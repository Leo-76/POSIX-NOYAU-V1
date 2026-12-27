int sprintf(char *d, const char *m, ...) { va_list a; va_start(a, m); int r = vsprintf(d, m, a); va_end(a); return r; }
