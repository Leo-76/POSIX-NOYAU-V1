int fcntl(int f, int c, ...) { va_list a; va_start(a, c); int v = va_arg(a, int); va_end(a); return S3(fcntl, f, c, v); }
