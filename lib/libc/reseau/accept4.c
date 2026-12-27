int accept4(int s, struct sockaddr *a, socklen_t *n, int f) { BLOQUANT(int, A(accept4, s, a, n, f, 0, 0)); }
