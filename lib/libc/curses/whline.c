int whline(WINDOW *w, chtype c, int n) { for (int x = w->cx; x < w->lx && n > 0; x++, n--) w->l[w->cy][x] = habille(w, c ? c : ACS_HLINE); apres_ecriture(w); return OK; }
