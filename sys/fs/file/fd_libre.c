int fd_libre(int min) { for (int i = min; i < (int)cur->lim[4].cur; i++) if (!cur->fd[i]) return i; return -EMFILE; }
