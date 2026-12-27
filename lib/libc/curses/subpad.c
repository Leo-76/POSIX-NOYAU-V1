WINDOW *subpad(WINDOW *m, int ly, int lx, int y, int x) { return m->tampon ? derwin(m, ly, lx, y, x) : NULL; }
