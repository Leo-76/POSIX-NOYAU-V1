pid_t _Fork(void) { return (pid_t)syscall(SYS_fork, 0, 0, 0); }
