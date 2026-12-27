int tcdrain(int f) { return syscall(SYS_ioctl, f, TCSBRK, 1); }
