int pthread_sigmask(int comment, const sigset_t *e, sigset_t *s) { return sigprocmask(comment, e, s) ? errno : 0; }
