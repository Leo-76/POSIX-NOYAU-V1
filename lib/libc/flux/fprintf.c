int fprintf(FILE *f, const char *m, ...) { va_list a; va_start(a, m); int r = vfprintf(f, m, a); va_end(a); return r; }
