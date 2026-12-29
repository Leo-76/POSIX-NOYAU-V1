void errx(int code, const char *m, ...) { va_list a; va_start(a, m); verrx(code, m, a); }
