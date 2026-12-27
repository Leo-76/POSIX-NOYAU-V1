int wechochar(WINDOW *w, chtype c) { return waddch(w, c) == ERR ? ERR : wrefresh(w); }
