int sigtimedwait(const sigset_t *s, siginfo_t *i, const struct timespec *t) { __entre_point(); int r = S3(sigtimedwait, s, i, t); __sort_point(); return r; }
