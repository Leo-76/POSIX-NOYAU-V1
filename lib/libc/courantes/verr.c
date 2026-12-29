void verr(int code, const char *m, va_list a) { vwarn(m, a); exit(code); }
