int winsdelln(WINDOW *w, int n) { if (n) decale(w, w->cy, w->ly - 1, -n); apres_ecriture(w); return OK; }
