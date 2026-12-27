void wsyncdown(WINDOW *w) { for (WINDOW *m = w; m->mere; m = m->mere) if (is_wintouched(m->mere)) { touchwin(w); return; } }
