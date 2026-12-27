char *setstate(char *s) { char *avant = (char *)etat_r; etat_r = (unsigned long *)(((unsigned long)s + 7) & ~7UL); return avant; }
