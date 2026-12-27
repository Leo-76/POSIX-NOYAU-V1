int mprotect(void *a, size_t n, int p) { return syscall(SYS_mprotect, (long)a, n, p); }
