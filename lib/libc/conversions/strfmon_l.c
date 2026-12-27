ssize_t strfmon_l(char *d, size_t n, locale_t l, const char *f, ...) { (void)l; va_list a; va_start(a, f); ssize_t r = montant(d, n, f, a); va_end(a); return r; }
