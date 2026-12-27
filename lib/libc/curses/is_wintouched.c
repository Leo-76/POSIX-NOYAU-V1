bool is_wintouched(WINDOW *w) { for (int y = 0; y < w->ly; y++) if (is_linetouched(w, y)) return 1; return 0; }
