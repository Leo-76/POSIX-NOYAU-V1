int execv(const char *p, char *const a[]) { return execve(p, a, environ); }
