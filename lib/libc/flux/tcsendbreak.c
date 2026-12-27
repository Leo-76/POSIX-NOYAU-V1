int tcsendbreak(int f, int d) { (void)d; return syscall(SYS_ioctl, f, TCSBRK, 0); }
