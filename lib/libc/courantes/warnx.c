void warnx(const char *m, ...) { va_list a; va_start(a, m); vwarnx(m, a); va_end(a); }
