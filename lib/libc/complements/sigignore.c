int sigignore(int s) { return signal(s, SIG_IGN) == SIG_ERR ? -1 : 0; }
