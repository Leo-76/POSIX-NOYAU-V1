int wattroff(WINDOW *w, int a) { if (a & A_COLOR) a |= A_COLOR; w->attr &= ~(a & A_ATTRIBUTES); return OK; }
