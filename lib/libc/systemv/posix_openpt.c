int posix_openpt(int f) { return open("/dev/ptmx", f); }
