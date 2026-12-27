static void ouvre_case(WINDOW *w, int x, chtype c)
{
    memmove(w->l[w->cy] + x + 1, w->l[w->cy] + x, (w->lx - x - 1) * sizeof(chtype));
    w->l[w->cy][x] = habille(w, c);
}
int winsch(WINDOW *w, chtype c) { ouvre_case(w, w->cx, c); apres_ecriture(w); return OK; }
