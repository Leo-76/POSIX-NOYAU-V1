int fd_libre(int min) { for (int i = min; i < OPEN_MAX; i++) if (!cur->fd[i]) return i; return -EMFILE; }
