void wsyncup(WINDOW *w) { for (WINDOW *m = w; m->mere; m = m->mere) wtouchln(m->mere, m->par_y, m->ly, 1); }
