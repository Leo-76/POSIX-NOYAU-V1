int wclear(WINDOW *w) { werase(w); w->clear = 1; return OK; }
