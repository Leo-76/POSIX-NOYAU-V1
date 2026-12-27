int werase(WINDOW *w) { for (int y = 0; y < w->ly; y++) blancs(w, y, 0, w->lx); w->cy = w->cx = 0; apres_ecriture(w); return OK; }
