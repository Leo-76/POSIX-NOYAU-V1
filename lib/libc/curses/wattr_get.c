int wattr_get(WINDOW *w, attr_t *a, short *p, void *o) { if (a) *a = w->attr; if (p) *p = PAIR_NUMBER(w->attr); return OK; }
