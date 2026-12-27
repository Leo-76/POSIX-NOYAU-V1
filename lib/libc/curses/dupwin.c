WINDOW *dupwin(WINDOW *m)
{
    WINDOW *w = cree_pleine(m->ly, m->lx, m->by, m->bx);
    if (!w) return NULL;
    for (int y = 0; y < m->ly; y++) memcpy(w->l[y], m->l[y], m->lx * sizeof(chtype));
    w->cy = m->cy; w->cx = m->cx; w->attr = m->attr; w->fond = m->fond; w->scroll = m->scroll; w->keypad = m->keypad;
    w->delai = m->delai; w->leave = m->leave; w->haut = m->haut; w->bas = m->bas; w->tampon = m->tampon;
    return w;
}
