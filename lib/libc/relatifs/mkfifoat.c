int mkfifoat(int d, const char *p, mode_t m) { return mknodat(d, p, (m & 07777) | S_IFIFO, 0); }
