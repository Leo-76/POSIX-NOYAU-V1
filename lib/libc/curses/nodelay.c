int nodelay(WINDOW *w, bool v) { w->delai = v ? 0 : -1; return OK; }
