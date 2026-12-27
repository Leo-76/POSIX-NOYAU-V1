int sigwaitinfo(const sigset_t *s, siginfo_t *i) { return sigtimedwait(s, i, NULL); }
