int sigdelset(sigset_t *s, int n) { if (!bon(n)) return -1; *s &= ~(1UL << (n - 1)); return 0; }
