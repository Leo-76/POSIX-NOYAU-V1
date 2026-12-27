int wattrset(WINDOW *w, int a) { w->attr = a & A_ATTRIBUTES; return OK; }
