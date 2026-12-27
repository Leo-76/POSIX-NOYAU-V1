int sigrelse(int s) { sigset_t m; return un_masque(s, &m) ? -1 : sigprocmask(SIG_UNBLOCK, &m, NULL); }
