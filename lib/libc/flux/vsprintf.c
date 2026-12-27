int vsprintf(char *d, const char *m, va_list a) { return vsnprintf(d, 0x7fffffff, m, a); }
