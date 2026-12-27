int fscanf(FILE *f, const char *m, ...) { va_list a; va_start(a, m); struct source x = { f, 0, 0 }; int r = balaye(&x, m, a); va_end(a); return r; }
