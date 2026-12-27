int wclrtoeol(WINDOW *w) { blancs(w, w->cy, w->cx, w->lx); apres_ecriture(w); return OK; }
