int mvwin(WINDOW *w, int y, int x) { if (w->tampon || y < 0 || x < 0 || y + w->ly > LINES || x + w->lx > COLS) return ERR; w->by = y; w->bx = x; return OK; }
