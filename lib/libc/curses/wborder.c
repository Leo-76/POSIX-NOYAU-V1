int wborder(WINDOW *w, chtype g, chtype d, chtype h, chtype b, chtype hg, chtype hd, chtype bg, chtype bd)
{
    int X = w->lx - 1, Y = w->ly - 1;
    for (int x = 1; x < X; x++) w->l[0][x] = habille(w, h ? h : ACS_HLINE), w->l[Y][x] = habille(w, b ? b : ACS_HLINE);
    for (int y = 1; y < Y; y++) w->l[y][0] = habille(w, g ? g : ACS_VLINE), w->l[y][X] = habille(w, d ? d : ACS_VLINE);
    w->l[0][0] = habille(w, hg ? hg : ACS_ULCORNER); w->l[0][X] = habille(w, hd ? hd : ACS_URCORNER);
    w->l[Y][0] = habille(w, bg ? bg : ACS_LLCORNER); w->l[Y][X] = habille(w, bd ? bd : ACS_LRCORNER);
    apres_ecriture(w);
    return OK;
}
