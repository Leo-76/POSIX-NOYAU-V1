int getgroups(int n, gid_t *g) { return syscall(SYS_getgroups, n, (long)g, 0); }
