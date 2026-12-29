void err(int code, const char *m, ...) { va_list a; va_start(a, m); verr(code, m, a); }
