int wclrtobot(WINDOW *w) { blancs(w, w->cy, w->cx, w->lx); for (int y = w->cy + 1; y < w->ly; y++) blancs(w, y, 0, w->lx); apres_ecriture(w); return OK; }
