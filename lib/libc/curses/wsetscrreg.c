int wsetscrreg(WINDOW *w, int h, int b) { if (h < 0 || b >= w->ly || h >= b) return ERR; w->haut = h; w->bas = b; return OK; }
