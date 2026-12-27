int pair_content(short p, short *e, short *f) { if (p < 0 || p >= 64 || !E->couleurs) return ERR; *e = E->paires[p][0]; *f = E->paires[p][1]; return OK; }
