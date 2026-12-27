int gettimeofday(struct timeval *t, void *fuseau) { return syscall(SYS_gettimeofday, (long)t, 0, 0); }
