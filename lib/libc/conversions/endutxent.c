void endutxent(void) { if (ut_fd >= 0) close(ut_fd); ut_fd = -1; }
