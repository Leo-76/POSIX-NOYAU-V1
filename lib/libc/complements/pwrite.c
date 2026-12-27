ssize_t pwrite(int f, const void *b, size_t n, off_t o) { return a_la_position(SYS_pwrite, f, b, n, o); }
