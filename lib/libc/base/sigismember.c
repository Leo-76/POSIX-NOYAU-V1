int sigismember(const sigset_t *s, int n) { return bon(n) ? (*s >> (n - 1)) & 1 : -1; }
