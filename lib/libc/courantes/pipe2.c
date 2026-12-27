/* ---------- descripteurs, fichiers, machine ---------- */
int pipe2(int f[2], int d) { return syscall(SYS_pipe2, (long)f, d, 0); }
