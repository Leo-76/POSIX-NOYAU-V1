void wbkgdset(WINDOW *w, chtype c) { w->fond = (c & A_CHARTEXT) ? c : c | ' '; }
