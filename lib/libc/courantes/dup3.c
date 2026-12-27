int dup3(int a, int b, int d) { return syscall(SYS_dup3, a, b, d); }
