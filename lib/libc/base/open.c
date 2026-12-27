int open(const char *p, int fl, ...) { va_list a; va_start(a, fl); int m = (fl & O_CREAT) ? va_arg(a, int) : 0; va_end(a); __point_annulation(); return S3(open, p, fl, m); }
