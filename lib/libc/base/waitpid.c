pid_t waitpid(pid_t p, int *s, int o) { BLOQUANT(pid_t, S3(wait4, p, s, o)); }
