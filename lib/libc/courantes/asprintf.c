int asprintf(char **d, const char *f, ...) { va_list a; va_start(a, f); int r = vasprintf(d, f, a); va_end(a); return r; }
