WINDOW *subwin(WINDOW *m, int ly, int lx, int by, int bx) { return derwin(m, ly, lx, by - m->by, bx - m->bx); }
