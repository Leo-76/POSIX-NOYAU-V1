in_addr_t inet_addr(const char *s) { unsigned a; return lit4(s, (unsigned char *)&a, 1) ? a : INADDR_NONE; }
