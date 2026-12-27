/* ---------- attributs ---------- */
int wattron(WINDOW *w, int a) { if (a & A_COLOR) w->attr &= ~A_COLOR; w->attr |= a & A_ATTRIBUTES; return OK; }
