int unlockpt(int fd) { int n = 0; if (maitre(fd, &n)) return -1; n = 0; return (int)S3(ioctl, fd, TIOCSPTLCK, &n); }
