int tcflush(int f, int q) { return syscall(SYS_ioctl, f, TCFLSH, q); }
