int mvderwin(WINDOW *w, int y0, int x0)
{
    WINDOW *m = w->mere;
    if (!m || y0 < 0 || x0 < 0 || y0 + w->ly > m->ly || x0 + w->lx > m->lx) return ERR;
    w->par_y = y0; w->par_x = x0;
    for (int y = 0; y < w->ly; y++) w->l[y] = m->l[y0 + y] + x0;
    return OK;
}
