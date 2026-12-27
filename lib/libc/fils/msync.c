int msync(void *a, size_t n, int f) { __point_annulation(); return syscall(SYS_msync, (long)a, n, f); }
