ssize_t recvmsg(int s, struct msghdr *m, int f) { BLOQUANT(ssize_t, A(recvmsg, s, m, f, 0, 0, 0)); }
