ssize_t strfmon(char *d, size_t n, const char *f, ...) { va_list a; va_start(a, f); ssize_t r = montant(d, n, f, a); va_end(a); return r; }
