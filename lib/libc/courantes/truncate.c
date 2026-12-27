int truncate(const char *c, off_t n) { return syscall(SYS_truncate, (long)c, n, 0); }
