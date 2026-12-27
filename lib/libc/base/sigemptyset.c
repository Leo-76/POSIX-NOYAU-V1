static int bon(int s) { if (s > 0 && s < NSIG) return 1; errno = EINVAL; return 0; }
int sigemptyset(sigset_t *s) { *s = 0; return 0; }
