int sscanf(const char *s, const char *m, ...) { va_list a; va_start(a, m); struct source x = { 0, s, 0 }; int r = balaye(&x, m, a); va_end(a); return r; }
