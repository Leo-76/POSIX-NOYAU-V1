void wtimeout(WINDOW *w, int ms) { w->delai = ms < 0 ? -1 : ms; }
