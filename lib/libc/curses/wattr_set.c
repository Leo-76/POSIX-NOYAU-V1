int wattr_set(WINDOW *w, attr_t a, short p, void *o) { w->attr = (a & A_ATTRIBUTES & ~A_COLOR) | COLOR_PAIR(p); return OK; }
