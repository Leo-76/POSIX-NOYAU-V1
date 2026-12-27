WINDOW *derwin(WINDOW *m, int ly, int lx, int y0, int x0)
{
    if (!ly) ly = m->ly - y0;
    if (!lx) lx = m->lx - x0;
    if (ly <= 0 || lx <= 0 || y0 < 0 || x0 < 0 || y0 + ly > m->ly || x0 + lx > m->lx) return NULL;
    WINDOW *w = cree(ly, lx, m->by + y0, m->bx + x0);
    if (!w) return NULL;
    w->fille = 1; w->attr = m->attr; w->fond = m->fond; w->mere = m; w->par_y = y0; w->par_x = x0; w->tampon = m->tampon;
    for (int y = 0; y < ly; y++) w->l[y] = m->l[y0 + y] + x0;
    return w;
}
