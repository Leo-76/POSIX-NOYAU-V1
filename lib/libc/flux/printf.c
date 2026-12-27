int printf(const char *m, ...) { va_list a; va_start(a, m); int r = vfprintf(stdout, m, a); va_end(a); return r; }
