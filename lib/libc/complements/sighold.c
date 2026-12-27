static int un_masque(int s, sigset_t *m) { sigemptyset(m); return sigaddset(m, s); }
int sighold(int s) { sigset_t m; return un_masque(s, &m) ? -1 : sigprocmask(SIG_BLOCK, &m, NULL); }
