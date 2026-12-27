ssize_t send(int s, const void *b, size_t n, int f) { return sendto(s, b, n, f, NULL, 0); }
