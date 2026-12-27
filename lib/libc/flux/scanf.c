int scanf(const char *m, ...) { va_list a; va_start(a, m); struct source x = { stdin, 0, 0 }; int r = balaye(&x, m, a); va_end(a); return r; }
