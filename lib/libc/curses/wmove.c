static void apres_ecriture(WINDOW *w) { if (w->synchro) wsyncup(w); if (w->immediat) wrefresh(w); }

/* ---------- ecriture dans les fenetres ---------- */
int wmove(WINDOW *w, int y, int x) { if (y < 0 || x < 0 || y >= w->ly || x >= w->lx) return ERR; w->cy = y; w->cx = x; return OK; }
