int munlock(const void *a, size_t n) { return syscall(SYS_mlock, (long)a, n, 0); }
