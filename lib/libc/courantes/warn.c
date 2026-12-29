void warn(const char *m, ...) { va_list a; va_start(a, m); vwarn(m, a); va_end(a); }
