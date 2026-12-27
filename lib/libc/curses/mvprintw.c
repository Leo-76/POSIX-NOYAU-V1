int mvprintw(int y, int x, const char *f, ...) { WINDOW *w_ = stdscr; if (wmove(w_, y, x)) return ERR; AVEC(vw_printw); }
