int munmap(void *a, size_t n) { return syscall(SYS_munmap, (long)a, n, 0); }
