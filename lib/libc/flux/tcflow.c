int tcflow(int f, int q) { return syscall(SYS_ioctl, f, TCXONC, q); }
