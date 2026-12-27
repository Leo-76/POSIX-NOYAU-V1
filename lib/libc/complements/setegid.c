int setegid(gid_t g) { return syscall(SYS_setreuid_effectif, g, 1, 0); }
