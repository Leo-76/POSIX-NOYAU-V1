int statvfs(const char *c, struct statvfs *s) { return syscall(SYS_statvfs, (long)c, (long)s, 0); }
