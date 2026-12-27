int mvwprintw(WINDOW *w_, int y, int x, const char *f, ...) { if (wmove(w_, y, x)) return ERR; AVEC(vw_printw); }
