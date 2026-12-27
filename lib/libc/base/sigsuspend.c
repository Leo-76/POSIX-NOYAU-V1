int sigsuspend(const sigset_t *s) { BLOQUANT(int, S1(sigsuspend, s)); }
