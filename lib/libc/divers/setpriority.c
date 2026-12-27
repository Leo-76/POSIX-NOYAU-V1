int setpriority(int genre, id_t qui, int v) { return syscall(SYS_setpriority, genre, qui, v); }
