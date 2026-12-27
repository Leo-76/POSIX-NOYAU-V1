int wdelch(WINDOW *w) { memmove(w->l[w->cy] + w->cx, w->l[w->cy] + w->cx + 1, (w->lx - w->cx - 1) * sizeof(chtype)); w->l[w->cy][w->lx - 1] = w->fond; apres_ecriture(w); return OK; }
