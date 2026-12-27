void wcursyncup(WINDOW *w) { for (WINDOW *m = w; m->mere; m = m->mere) m->mere->cy = m->par_y + m->cy, m->mere->cx = m->par_x + m->cx; }
