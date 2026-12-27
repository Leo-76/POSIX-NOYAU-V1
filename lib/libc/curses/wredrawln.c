int wredrawln(WINDOW *w, int y, int n)
{
    /* l'ecran est peut-etre abime a cet endroit : oublier ce qui y est affiche */
    for (int i = y; i < y + n && i < w->ly && E->cour; i++) {
        int Y = E->marge + w->by + i;
        if (i >= 0 && Y < E->lignes) for (int x = w->bx; x < w->bx + w->lx && x < E->colonnes; x++) E->cour->l[Y][x] = 0;
    }
    return wtouchln(w, y, n, 1);
}
