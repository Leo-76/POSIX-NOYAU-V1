struct utmpx *getutxent(void) { return ut_ouvre() >= 0 && read(ut_fd, &ut, sizeof ut) == sizeof ut ? &ut : NULL; }
