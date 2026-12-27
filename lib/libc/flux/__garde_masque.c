void __garde_masque(sigjmp_buf e, int garde) { e->a_masque = garde; if (garde) sigprocmask(SIG_BLOCK, 0, &e->masque); }
