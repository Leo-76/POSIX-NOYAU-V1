int wvline(WINDOW *w, chtype c, int n) { for (int y = w->cy; y < w->ly && n > 0; y++, n--) w->l[y][w->cx] = habille(w, c ? c : ACS_VLINE); apres_ecriture(w); return OK; }
