ssize_t recv(int s, void *b, size_t n, int f) { return recvfrom(s, b, n, f, NULL, NULL); }
