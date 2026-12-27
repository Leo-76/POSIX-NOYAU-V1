int winstr(WINDOW *w, char *s) { return winnstr(w, s, -1) < 0 ? ERR : OK; }
