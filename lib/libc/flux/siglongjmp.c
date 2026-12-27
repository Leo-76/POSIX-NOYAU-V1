void siglongjmp(sigjmp_buf e, int v) { if (e->a_masque) sigprocmask(SIG_SETMASK, &e->masque, 0); longjmp(e->j, v); }
