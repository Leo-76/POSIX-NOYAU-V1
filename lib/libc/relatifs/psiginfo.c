void psiginfo(const siginfo_t *i, const char *texte) { psignal(i->si_signo, texte); }
