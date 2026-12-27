ssize_t sendmsg(int s, const struct msghdr *m, int f) { BLOQUANT(ssize_t, A(sendmsg, s, m, f, 0, 0, 0)); }
