int vfscanf(FILE *f, const char *m, va_list a) { struct source x = { f, 0, 0 }; va_list c; __builtin_va_copy(c, a); int r = balaye(&x, m, c); __builtin_va_end(c); return r; }
