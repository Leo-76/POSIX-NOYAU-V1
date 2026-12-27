int mkfifo(const char *p, mode_t m) { return mknod(p, S_IFIFO | m, 0); }
