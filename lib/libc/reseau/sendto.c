ssize_t sendto(int s, const void *b, size_t n, int f, const struct sockaddr *a, socklen_t l) { BLOQUANT(ssize_t, A(sendto, s, b, n, f, a, l)); }
