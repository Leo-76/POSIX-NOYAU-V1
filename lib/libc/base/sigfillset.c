int sigfillset(sigset_t *s) { *s = ~0UL; return 0; }
