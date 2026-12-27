int wcolor_set(WINDOW *w, short p, void *o) { w->attr = (w->attr & ~A_COLOR) | COLOR_PAIR(p); return OK; }
