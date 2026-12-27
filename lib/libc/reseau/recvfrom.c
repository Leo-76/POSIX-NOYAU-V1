ssize_t recvfrom(int s, void *b, size_t n, int f, struct sockaddr *a, socklen_t *l) { BLOQUANT(ssize_t, A(recvfrom, s, b, n, f, a, l)); }
