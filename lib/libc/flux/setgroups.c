int setgroups(size_t n, const gid_t *g) { return syscall(SYS_setgroups, n, (long)g, 0); }
