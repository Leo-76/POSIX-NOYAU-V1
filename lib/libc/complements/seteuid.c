int seteuid(uid_t u) { return syscall(SYS_setreuid_effectif, u, 0, 0); }
