static int synchro(int f) { struct stat s; __point_annulation(); if (fstat(f, &s)) return -1; if (!S_ISREG(s.st_mode) && !S_ISDIR(s.st_mode)) { errno = EINVAL; return -1; } return syscall(SYS_sync, 0, 0, 0); }
int fsync(int f) { return synchro(f); }
