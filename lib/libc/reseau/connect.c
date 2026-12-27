int connect(int s, const struct sockaddr *a, socklen_t n) { BLOQUANT(int, A(connect, s, a, n, 0, 0, 0)); }
